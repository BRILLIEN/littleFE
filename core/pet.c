#include "pet.h"
#include <math.h>
#include <stddef.h>

uint32_t save_crc(const void *data, size_t n)
{
    const uint8_t *d = data;
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *d++;
        for (int i = 0; i < 8; i++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}
static bool unit(float v) { return isfinite(v) && v >= -0.01f && v <= 1.01f; }
bool save_ok(const save_t *s)
{
    const brain_t *b = &s->b;
    const checkin_t *c = &s->c;
    const growth_t *g = &s->g;
    if (s->magic != SAVE_MAGIC || b->version != BRAIN_VERSION || c->version != CK_VERSION || g->version != GROWTH_VERSION) return false;
    if (b->now < 86400 || b->now > 86400LL * 100000 || b->cfg.quiet_from > 23 || b->cfg.quiet_to > 23 || b->cfg.evening > 23) return false;
    if (!unit(b->energy) || !unit(b->fun) || !unit(b->love) || !unit(b->annoy) || !unit(b->lively) || !unit(b->clingy) || !unit(b->sassy)) return false;
    for (int i = 0; i < 24; i++) if (!isfinite(b->habit[i])) return false;
    for (int i = 0; i < CK_EX_COUNT; i++) if (!isfinite(b->likes[i]) || !c->goal_ex[i]) return false;
    if (b->react < 0 || b->react >= CAT_MOODS || b->idle < 0 || b->idle >= CAT_MOODS || b->workout < -1 || b->workout >= CK_EX_COUNT || b->slot < 0) return false;
    int32_t day = (int32_t)(b->now / 86400);
    if (c->start < 0 || c->start > c->today || c->today < day - 1 || c->today > day + 1 || c->goal_steps < 1 || c->goal_steps > 100000 || !c->goal_workout_min) return false;
    return g->today >= 0 && g->today <= c->today && g->level >= 1 && g->level <= FE_COUNT + 1;
}

/* ---------- 收发 ---------- */
static void put32(uint8_t *d, uint32_t v) { for (int i = 0; i < 4; i++) d[i] = (uint8_t)(v >> 8 * i); }
static uint32_t get32(const uint8_t *d) { return d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24; }

static void out(pet_t *p, uint8_t type, const uint8_t *d, int n)
{
    uint8_t f[256];
    int room = p->frame_max - 2;
    if (!p->linked) return;
    for (int i = 0, at = 0; at < n || !i; i++) {
        int k = n - at < room ? n - at : room;
        f[0] = type, f[1] = (uint8_t)(i | (at + k >= n ? 0x80 : 0));
        if (k) memcpy(f + 2, d + at, (size_t)k);
        p->send(p->ctx, f, k + 2), at += k;
    }
}
static void info(pet_t *p)
{
    uint8_t d[11] = {PET_PROTO, p->trusted, p->where};
    put32(d + 3, p->lease), d[7] = (uint8_t)p->battery, d[8] = p->charging, d[9] = sizeof(save_t) & 255, d[10] = sizeof(save_t) >> 8;
    out(p, MSG_INFO, d, sizeof d);
}
static void cat(pet_t *p, bool hand_over)
{
    static uint8_t d[9 + sizeof(save_t)];
    save_t s;
    save_pack(&s, &p->b, &p->c, &p->g);
    d[0] = hand_over, put32(d + 1, p->lease), put32(d + 5, save_crc(&s, sizeof s));
    memcpy(d + 9, &s, sizeof s);
    out(p, MSG_CAT, d, sizeof d);
}
static void send_look(pet_t *p)
{
    uint8_t d[PET_LOOK * 4];
    for (int i = 0; i < PET_LOOK; i++) put32(d + 4 * i, p->look[i]);
    out(p, MSG_LOOK, d, sizeof d);
}
static void moved(pet_t *p, int where) /* 换了地方：换编号、马上存盘、告诉手机 */
{
    p->where = (uint8_t)where, p->pending = false, p->store_now = true, p->mirror_at = 0;
    if (where == PET_HOME) p->lease++, p->come_at = 0, p->wand = false;
    info(p);
}
/* 手机送来的存档能不能收：编号对、内容完整、时间不超前 */
static bool accept(pet_t *p, const uint8_t *d, int n)
{
    save_t s;
    if (n != 9 + (int)sizeof s || get32(d + 1) != p->lease) return false;
    memcpy(&s, d + 9, sizeof s);
    if (get32(d + 5) != save_crc(&s, sizeof s) || !save_ok(&s) || (p->base && s.b.now > pet_now(p) + 300)) return false;
    p->b = s.b, p->c = s.c, p->g = s.g, p->changed = true;
    return true;
}
static bool look_ok(const uint32_t *v)
{
    static const uint32_t top[] = {CAT_PATTERNS - 1, 115, 130, 3, WEAR_COUNT - 1};
    for (int i = 0; i < PET_LOOK; i++) if (v[i] > (i < 8 ? 0xFFFFFFu : top[i - 8])) return false;
    return true;
}
static void welcome(pet_t *p)
{
    p->trusted = true, p->asking = false, p->mirror_at = 0;
    if (p->where != PET_EMPTY) send_look(p); /* 先外貌，后去处：手机收到 INFO 时已经知道它长什么样 */
    info(p);
}

static void message(pet_t *p, uint8_t type, const uint8_t *d, int n)
{
    if (type == MSG_HELLO) {
        if (n != 25 || d[0] != PET_PROTO) { info(p); return; }
        int64_t t = (int64_t)((uint64_t)get32(d + 17) | (uint64_t)get32(d + 21) << 32);
        bool known = false;
        for (int i = 0; i < p->nkeys; i++) known |= !memcmp(p->keys[i], d + 1, 16);
        memcpy(p->asker, d + 1, 16);
        if (t > 86400LL * 365 * 50 && t < 86400LL * 365 * 200 && (known || !p->base)) pet_set_time(p, t), p->time_new = true;
        if (known) welcome(p);
        else p->trusted = false, p->asking = true, p->ask_at = p->ms, info(p);
        return;
    }
    if (!p->trusted) return;
    switch (type) {
    case MSG_TAKE:
        if (p->where == PET_HOME && !p->b.away) p->lease++, p->pending = true, p->pend_at = p->ms, cat(p, true);
        else info(p);
        break;
    case MSG_GOT:
        if (n == 4 && p->pending && get32(d) == p->lease) moved(p, PET_LENT);
        else info(p);
        break;
    case MSG_GIVE:
        if (p->where == PET_LENT && accept(p, d, n)) moved(p, PET_HOME);
        else info(p);
        break;
    case MSG_BACKUP: if (p->where == PET_LENT) accept(p, d, n); break;
    case MSG_LOOK: {
        uint32_t v[PET_LOOK];
        if (n != sizeof v) break;
        for (int i = 0; i < PET_LOOK; i++) v[i] = get32(d + 4 * i);
        if (look_ok(v)) memcpy(p->look, v, sizeof v), p->look_new = p->changed = true;
        break;
    }
    case MSG_ACT:
        if (n == 9 && p->where == PET_HOME) pet_act(&p->b, &p->c, &p->g, d[0], (int32_t)get32(d + 1), (int32_t)get32(d + 5)), p->changed = true, p->mirror_at = 0;
        break;
    case MSG_WAND: p->wand = n == 1 && d[0] && p->where == PET_LENT, p->center |= p->wand; break;
    case MSG_CENTER: p->center = true; break;
    case MSG_RECALL: if (p->where == PET_LENT) moved(p, PET_HOME); break;
    default: break;
    }
}
void pet_rx(pet_t *p, const uint8_t *f, int n)
{
    if (n < 2) return;
    p->heard_at = p->ms;
    int i = f[1] & 0x7F, k = n - 2;
    if (!i) p->rx_n = 0, p->rx_next = 0;
    if (i != p->rx_next || p->rx_n + k > PET_MSG) { p->rx_next = -1; return; } /* 丢了一帧：整条作废，等下一条 */
    memcpy(p->rx + p->rx_n, f + 2, (size_t)k);
    p->rx_n += k, p->rx_next++;
    if (f[1] & 0x80) p->rx_next = -1, message(p, f[0], p->rx, p->rx_n);
}

/* ---------- 平时 ---------- */
void pet_init(pet_t *p, const uint32_t look[PET_LOOK], void (*send)(void *, const uint8_t *, int), void *ctx)
{
    memset(p, 0, sizeof *p);
    memcpy(p->look, look, sizeof p->look);
    p->where = PET_EMPTY, p->send = send, p->ctx = ctx, p->battery = -1, p->rx_next = -1;
}
void pet_store(const pet_t *p, pet_save_t *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SAVE_MAGIC, s->lease = p->lease, s->where = p->where, s->nkeys = p->nkeys;
    memcpy(s->keys, p->keys, sizeof s->keys), memcpy(s->look, p->look, sizeof s->look);
    save_pack(&s->cat, &p->b, &p->c, &p->g);
    s->crc = save_crc(s, offsetof(pet_save_t, crc));
}
bool pet_load(pet_t *p, const pet_save_t *s)
{
    if (s->magic != SAVE_MAGIC || s->crc != save_crc(s, offsetof(pet_save_t, crc)) || s->where > PET_EMPTY || s->nkeys > PET_KEYS || !look_ok(s->look)) return false;
    if (s->where != PET_EMPTY && !save_ok(&s->cat)) return false;
    p->lease = s->lease, p->where = s->where, p->nkeys = s->nkeys;
    memcpy(p->keys, s->keys, sizeof p->keys), memcpy(p->look, s->look, sizeof p->look);
    p->b = s->cat.b, p->c = s->cat.c, p->g = s->cat.g;
    return true;
}
void pet_set_time(pet_t *p, int64_t local) { p->base = local - p->ms / 1000; }
int64_t pet_now(const pet_t *p) { return p->base ? p->base + p->ms / 1000 : 0; }

void pet_tick(pet_t *p, int64_t ms)
{
    p->ms = ms;
    if (p->asking && ms - p->ask_at > 60000) p->asking = false;
    if (p->pending && ms - p->pend_at > 5000) p->pending = false, p->lease++, info(p); /* 手机没回话：作废，猫还在家 */
    if (p->where == PET_LENT && ((!p->linked && ms - p->lost_at > PET_RETURN_S * 1000) || (p->come_at && ms - p->come_at > 12000) || (p->linked && ms - p->heard_at > PET_QUIET_S * 1000))) moved(p, PET_HOME);
    if (p->where != PET_HOME) return;
    int64_t now = pet_now(p);
    if (now) {
        if (now > p->b.now + 60) p->changed = true;
        brain_update(&p->b, &p->c, now);
        uint8_t d[3] = {0, (uint8_t)brain_say(&p->b), 0};
        if (d[1] && p->trusted) out(p, MSG_SAY, d, 3);
        for (grow_event_t e; (e = growth_update(&p->g, &p->c, !p->b.asleep && !p->b.away)).kind;) {
            if (e.kind == GROW_LEVEL) brain_show(&p->b, CAT_LOVE, 60);
            if (e.kind == GROW_GIFT) brain_show(&p->b, CAT_HAPPY, 60);
            d[0] = (uint8_t)e.kind, d[1] = (uint8_t)e.id, d[2] = e.fresh, p->changed = true;
            if (p->trusted) out(p, MSG_SAY, d, 3);
        }
    }
    if (p->trusted && !p->pending && ms >= p->mirror_at) p->mirror_at = ms + 5000, info(p), cat(p, false);
}

void pet_born(pet_t *p, uint32_t seed)
{
    int64_t t = pet_now(p);
    if (!t || p->where != PET_EMPTY) return;
    ck_init(&p->c, (int32_t)(t / 86400)), brain_init(&p->b, t, seed), growth_init(&p->g, (int32_t)(t / 86400), seed ^ 0x5bd1e995u);
    p->where = PET_HOME, p->store_now = true, p->mirror_at = 0;
    if (p->trusted) send_look(p), info(p);
}
void pet_show(pet_t *p, cat_t *cat)
{
    if (p->look_new) {
        const uint32_t *v = p->look;
        cat_look_t l = {v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], (uint8_t)v[8], (uint8_t)v[9], (uint8_t)v[10], (uint8_t)v[11], (uint8_t)v[12]};
        p->look_new = false, cat_set_look(cat, &l);
    }
    if (p->where == PET_LENT) { cat_set_away(cat, p->wand ? CAT_SCENE_WAND : CAT_SCENE_NEST), cat_set_ring(cat, -1); return; }
    brain_out_t o = {.mood = CAT_NEUTRAL, .ring = -1};
    if (p->where == PET_HOME) brain_get(&p->b, &p->c, &o);
    if (p->asking) o.mood = CAT_CURIOUS, o.away = false, o.ring = 1 - (float)(p->ms - p->ask_at) / 60000; /* 有手机想连：一圈倒计时，等你按 BOOT */
    cat_set_away(cat, o.away ? CAT_SCENE_NOTE : CAT_SCENE_FACE), cat_set_mood(cat, o.mood), cat_set_ring(cat, o.ring);
}

void pet_link_up(pet_t *p, int frame_max)
{
    p->linked = true, p->trusted = p->asking = p->wand = false, p->rx_next = -1, p->heard_at = p->ms;
    p->frame_max = frame_max < 20 ? 20 : frame_max > 244 ? 244 : frame_max;
}
void pet_link_down(pet_t *p)
{
    if (p->pending) p->pending = false, p->lease++;
    p->linked = p->trusted = p->asking = p->wand = false, p->lost_at = p->ms, p->come_at = 0;
}
void pet_confirm(pet_t *p)
{
    if (!p->asking) return;
    if (p->nkeys == PET_KEYS) memmove(p->keys[0], p->keys[1], sizeof p->keys - 16), p->nkeys--; /* 忘掉最早的一台 */
    memcpy(p->keys[p->nkeys++], p->asker, 16);
    p->store_now = true;
    welcome(p);
}
void pet_shake(pet_t *p)
{
    if (p->where != PET_LENT || p->come_at) return;
    if (p->trusted) p->come_at = p->ms, out(p, MSG_COME, NULL, 0); /* 12 秒内没送回来，就用备份 */
    else moved(p, PET_HOME);
}
void pet_aim(pet_t *p, float x, float y)
{
    int16_t a = (int16_t)(x * 10000), b = (int16_t)(y * 10000);
    uint8_t d[4] = {(uint8_t)a, (uint8_t)(a >> 8), (uint8_t)b, (uint8_t)(b >> 8)};
    if (p->wand) out(p, MSG_AIM, d, 4);
}

bool pet_act(brain_t *b, checkin_t *c, growth_t *g, int act, int32_t x, int32_t y)
{
    switch (act) {
    case ACT_STROKE: if (!b->away) growth_stroke(g, c->today); brain_stroke(b); return true;
    case ACT_POKE: brain_poke(b); return true;
    case ACT_STEPS: if (x > 0 && x <= 100000) brain_steps(b, c, (uint32_t)x); return true;
    case ACT_EXERCISE: if (x >= 0 && x < CK_EX_COUNT && y > 0 && y < 10000) brain_exercise(b, c, x, (uint16_t)y); return true;
    case ACT_REST: return ck_rest(c);
    case ACT_PHONE: return x > 0 && x < 1440 && ck_phone(c, c->today, ck_day_steps(c, c->today), (uint16_t)x);
    case ACT_PLAY: brain_play(b); return growth_play(g, c->today);
    case ACT_CFG:
        if (x == 4 && y >= 1000 && y <= 50000) c->goal_steps = (uint32_t)y;
        else if (x == 3 && y >= 0 && y <= 240) b->cfg.sit_min = (uint8_t)y;
        else if (x >= 0 && x < 3 && y >= 0 && y < 24) *(x == 0 ? &b->cfg.quiet_from : x == 1 ? &b->cfg.quiet_to : &b->cfg.evening) = (uint8_t)y;
        return true;
    default: return false;
    }
}
void pet_touch(pet_t *p, int act)
{
    if (p->where == PET_HOME) pet_act(&p->b, &p->c, &p->g, act, 0, 0), p->changed = true, p->mirror_at = 0;
}
