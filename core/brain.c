#include "brain.h"
#include "cat_face.h"
#include <math.h>
#include <string.h>

#define MIN 60
#define HOUR 3600
#define DAY 86400
#define SLOT (5 * MIN) /* 闲着时每 5 分钟换一件事 */

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static int hour_of(int64_t t) { return (int)(t % DAY / HOUR); }
static int32_t day_of(int64_t t) { return (int32_t)(t / DAY); }
static float rnd(brain_t *b)
{
    b->rng ^= b->rng << 13, b->rng ^= b->rng >> 17, b->rng ^= b->rng << 5;
    return (float)(b->rng % 10000) / 10000.0f;
}
static bool quiet(const brain_t *b, int64_t t)
{
    int h = hour_of(t), a = b->cfg.quiet_from, z = b->cfg.quiet_to;
    return a == z ? false : a < z ? h >= a && h < z : h >= a || h < z;
}
static void react(brain_t *b, int mood, int secs) { b->react = (int16_t)mood, b->react_until = b->now + secs; }

void brain_init(brain_t *b, int64_t now, uint32_t seed)
{
    memset(b, 0, sizeof *b);
    b->version = BRAIN_VERSION;
    b->cfg = (brain_cfg_t){.quiet_from = 23, .quiet_to = 8, .evening = 19, .sit_min = 60};
    b->now = b->moved_at = now;
    b->energy = b->fun = b->love = 0.8f;
    b->lively = b->clingy = b->sassy = 0.4f;
    b->rng = seed ? seed : 1;
    b->cheered_day = b->waited_day = -1;
    b->workout = -1;
    b->idle = CAT_CURIOUS;
}

int brain_usual_hour(const brain_t *b)
{
    int best = 0;
    for (int h = 1; h < 24; h++) if (b->habit[h] > b->habit[best]) best = h;
    return b->habit[best] >= 2 ? best : -1; /* 差不多三天在同一时间动过，才算习惯 */
}
brain_trait_t brain_trait(const brain_t *b)
{
    float m = fmaxf(b->lively, fmaxf(b->clingy, b->sassy));
    return m < 0.6f ? TRAIT_PLAIN : m == b->lively ? TRAIT_LIVELY : m == b->clingy ? TRAIT_CLINGY : TRAIT_SASSY;
}

/* 一天结束：性格挪一点，习惯淡一点 */
static void end_of_day(brain_t *b, const checkin_t *c, int32_t day)
{
    if (!ck_is_rest(c, day)) b->lively = clamp01(b->lively + (ck_is_done(c, day) ? 0.06f : -0.06f));
    b->clingy = clamp01(b->clingy + (b->strokes >= 6 ? 0.06f : b->strokes < 2 ? -0.04f : 0));
    b->sassy = clamp01(b->sassy + (b->pokes >= 5 ? 0.07f : -0.02f));
    for (int h = 0; h < 24; h++) b->habit[h] = b->habit[h] * 0.85f + (b->active_hours >> h & 1);
    for (int i = 0; i < CK_EX_COUNT; i++) b->likes[i] *= 0.9f;
    b->active_hours = 0, b->strokes = b->pokes = 0;
}

static void moved(brain_t *b) { b->moved_at = b->now, b->sat = false; }

static int pick(brain_t *b, const int (*pool)[2], int n) /* {表情, 权重} */
{
    int total = 0, i = 0;
    for (int k = 0; k < n; k++) total += pool[k][1];
    int r = (int)(rnd(b) * (float)total);
    while (i < n - 1 && r >= pool[i][1]) r -= pool[i++][1];
    return pool[i][0];
}
#define PICK(b, ...) pick(b, (const int[][2]){__VA_ARGS__}, (int)(sizeof((const int[][2]){__VA_ARGS__}) / sizeof(int[2])))

/* 闲着的时候自己找事做 */
static void next_idle(brain_t *b, const checkin_t *c)
{
    int h = hour_of(b->now), was = b->idle;
    int L = (int)(b->lively * 6), K = (int)(b->clingy * 6), S = (int)(b->sassy * 6);
    b->napping = false;
    for (int tries = 0; tries < 4; tries++) {
        switch (ck_stage(c)) {
        case CK_LISTLESS: b->idle = (int16_t)PICK(b, {CAT_TIRED, 4}, {CAT_BORED, 3}, {CAT_GLOOMY, 2}, {CAT_SLEEPY, 2}, {CAT_DULL, 1}); break;
        case CK_SULKING: b->idle = (int16_t)PICK(b, {CAT_INDIGNANT, 3}, {CAT_ANNOYED, 3}, {CAT_DESPONDENT, 2}, {CAT_HURT, 2}, {CAT_SKEPTICAL, 1}); break;
        default:
            if (ck_is_done(c, c->today)) /* 今天动过了：心情好 */
                b->idle = (int16_t)PICK(b, {CAT_CONTENT, 4}, {CAT_NEUTRAL, 2}, {CAT_HAPPY, 2}, {CAT_COMFY, 3}, {CAT_SMUG, 1 + S}, {CAT_CHEEKY, 1 + L}, {CAT_CURIOUS, 2});
            else
                b->idle = (int16_t)PICK(b, {CAT_NEUTRAL, 6}, {CAT_CURIOUS, 3 + L / 2}, {CAT_DULL, 2}, {CAT_COMFY, 2}, {CAT_CHEEKY, L / 2}, {CAT_SHY, K / 3}, {CAT_CYNICAL, S / 2}, {CAT_SUSPICIOUS, 1 + S / 3});
        }
        if (b->idle != was) break;
    }
    if ((h == 13 || h == 14) && rnd(b) < 0.5f - b->lively * 0.3f) b->napping = true; /* 午睡 */
}

static void nag(brain_t *b)
{
    static const int face[4] = {0, CAT_CURIOUS, CAT_URGE, CAT_ANGRY};
    if (b->nag < 3) b->nag++;
    b->say = (uint8_t)(SAY_NAG1 + b->nag - 1);
    react(b, face[b->nag], 40);
}

/* 该不该催：傍晚没达标，或者坐太久。先轻后重，不理就隔一会儿再来 */
static void maybe_nag(brain_t *b, const checkin_t *c)
{
    bool evening = hour_of(b->now) >= b->cfg.evening;
    bool sitting = b->cfg.sit_min && !b->sat && b->now - b->moved_at >= b->cfg.sit_min * MIN;
    if (ck_is_done(c, c->today) || ck_is_rest(c, c->today) || b->workout >= 0 || !(evening || sitting)) {
        b->nag = 0;
        return;
    }
    if (b->now < b->nag_at || (evening && b->nag >= 3)) return; /* 一晚最多三遍 */
    nag(b);
    b->nag_at = b->now + (evening ? 45 : 15) * MIN;
    if (!evening && b->nag == 3) b->sat = true, b->nag = 0; /* 叫过三遍就算了：也许你没把它带在身上 */
}

static void minute(brain_t *b, checkin_t *c, int64_t t)
{
    float h = (float)(t - b->now) / HOUR;
    int32_t before = day_of(b->now);
    if (hour_of(t) != hour_of(b->now)) b->hour_steps = 0;
    b->now = t;
    if (day_of(t) != before) {
        ck_tick(c, before);
        end_of_day(b, c, before);
        ck_tick(c, day_of(t));
        b->nag = 0;
    }
    bool left = ck_stage(c) == CK_RUNAWAY;
    if (left && !b->away) { /* 走了 */
        b->away = true, b->asleep = b->napping = false, b->workout = -1, b->say = SAY_LEFT;
        b->react_until = 0;
    } else if (!left && b->away) { /* 找回来了 */
        b->away = false, b->say = SAY_BACK, b->cheered_day = c->today;
        b->love = b->fun = 0.8f, b->energy = 0.7f, b->slot = 0;
        moved(b), react(b, CAT_LOVE, 60);
    }
    b->annoy = fmaxf(0, b->annoy - h * 30);
    if (b->away) return;

    if (b->asleep || b->napping) b->energy = clamp01(b->energy + 0.13f * h);
    else b->energy = clamp01(b->energy - 0.055f * h);
    if (!b->asleep) b->fun = clamp01(b->fun - 0.07f * h), b->love = clamp01(b->love - (0.05f + 0.05f * b->clingy) * h);

    bool night = quiet(b, t);
    if (!b->asleep && night && t >= b->up_until && b->workout < 0) b->asleep = true, b->napping = false;
    else if (b->asleep && !night) {
        b->asleep = false, b->woke_at = t, b->moved_at = t, b->sat = false; /* 睡醒重新开始计久坐 */
        b->say = SAY_MORNING, react(b, ck_stage(c) == CK_FINE ? CAT_HAPPY : CAT_SLEEPY, 30);
    }
    if (ck_is_done(c, c->today) && b->cheered_day != c->today) { /* 手机补传也走这里 */
        b->cheered_day = c->today, b->fun = clamp01(b->fun + 0.4f), b->love = clamp01(b->love + 0.2f), b->slot = 0;
        if (!b->asleep) b->say = SAY_CHEER, react(b, CAT_PROUD, 60);
    }
    if (b->workout >= 0 && t - b->workout_seen > 5 * MIN) b->workout = -1; /* 忘了结束 */
    if (b->asleep || night) return;

    if ((int32_t)(t / SLOT) != b->slot) b->slot = (int32_t)(t / SLOT), next_idle(b, c);
    int usual = brain_usual_hour(b);
    if (usual > 0 && t % DAY >= usual * HOUR - 30 * MIN && t % DAY < usual * HOUR && b->waited_day != c->today && !ck_is_done(c, c->today) &&
        !ck_is_rest(c, c->today)) {
        b->waited_day = c->today, b->say = SAY_WAIT;
        react(b, CAT_AMAZED, 60);
        b->nag_at = t + HOUR; /* 给你时间，先不催 */
    } else
        maybe_nag(b, c);
    if (b->love < 0.2f && !b->napping && b->say == SAY_NONE && t >= b->miss_at && t >= b->react_until) /* 冷落久了叫你一声，隔两小时才再叫 */
        b->miss_at = t + 2 * HOUR, b->say = SAY_MISS, react(b, CAT_LONELY, 20);
}

void brain_update(brain_t *b, checkin_t *c, int64_t now)
{
    if (now <= b->now) return; /* 时间倒退：等它追上来 */
    if (now - b->now > 30LL * DAY) b->now = now - 30LL * DAY;
    bool gap = now - b->now > 10 * MIN;
    while (b->now < now) minute(b, c, now - b->now > MIN ? b->now + MIN : now);
    if (gap && b->say != SAY_LEFT && b->say != SAY_BACK) b->say = SAY_NONE, b->react_until = 0; /* 补课时错过的叫声不再出 */
}

void brain_get(const brain_t *b, const checkin_t *c, brain_out_t *o)
{
    *o = (brain_out_t){.mood = CAT_NEUTRAL, .why = WHY_IDLE, .ring = -1, .suggest = CK_SQUAT};
    for (int i = 1; i < CK_EX_COUNT; i++) if (b->likes[i] > b->likes[o->suggest]) o->suggest = i;
#define SHOW(m, w) do { o->mood = (m), o->why = (w); return; } while (0)
    if (b->away) { o->away = true, o->ring = ck_progress(c); SHOW(CAT_NEUTRAL, WHY_AWAY); }
    if (b->workout >= 0) o->ring = ck_progress(c);
    if (b->now < b->react_until) {
        if (b->react == CAT_PROUD) o->ring = 1;
        if (b->react == CAT_URGE || b->react == CAT_ANGRY || b->react == CAT_AMAZED) o->ring = ck_progress(c);
        SHOW(b->react, WHY_REACT);
    }
    if (b->workout >= 0) SHOW(CAT_WORKOUT, WHY_WORKOUT);
    if (b->asleep) SHOW(CAT_ASLEEP, WHY_ASLEEP);
    if (b->woke_at && b->now - b->woke_at < 15 * MIN) SHOW(CAT_SLEEPY, WHY_WAKING);
    if (b->napping) SHOW(CAT_ASLEEP, WHY_NAP);
    if (ck_stage(c) == CK_SULKING) SHOW(b->idle, WHY_SULKING);
    if (ck_stage(c) == CK_LISTLESS) SHOW(b->idle, WHY_LISTLESS);
    if (b->energy < 0.15f) SHOW(CAT_TIRED, WHY_TIRED);
    if (b->love < 0.2f && b->slot % 3) SHOW(CAT_LONELY, WHY_LONELY); /* 留三分之一时间做别的 */
    if (b->fun < 0.2f && b->slot % 3) SHOW(CAT_BORED, WHY_BORED);
    SHOW(b->idle, ck_is_rest(c, c->today) ? WHY_RESTDAY : WHY_IDLE);
#undef SHOW
}

brain_say_t brain_say(brain_t *b)
{
    brain_say_t s = (brain_say_t)b->say;
    b->say = SAY_NONE;
    return s;
}

void brain_show(brain_t *b, int mood, int secs) { if (!b->away && !b->asleep) react(b, mood, secs); }

/* 被碰到时的共同反应；返回 false：它不在，或刚被吵醒 */
static bool touched(brain_t *b)
{
    if (b->away) return false;
    if (b->nag) b->nag--, b->nag_at = b->now + 30 * MIN; /* 理它了：语气退一级，过半小时再说 */
    if (b->asleep || b->napping) {
        b->asleep = b->napping = false, b->up_until = b->now + 5 * MIN;
        react(b, CAT_ANNOYED, 4);
        return false;
    }
    return true;
}
void brain_stroke(brain_t *b)
{
    if (b->strokes < UINT16_MAX) b->strokes++;
    if (!touched(b)) return;
    b->love = clamp01(b->love + 0.12f), b->fun = clamp01(b->fun + 0.03f), b->annoy = fmaxf(0, b->annoy - 1);
    b->say = SAY_PURR, react(b, b->love > 0.85f ? CAT_LOVE : CAT_HAPPY, 3);
}
void brain_poke(brain_t *b)
{
    if (b->pokes < UINT16_MAX) b->pokes++;
    if (!touched(b)) return;
    b->annoy += 1;
    if (b->annoy < 4) b->say = SAY_OUCH, react(b, CAT_OUCH, 1);
    else b->say = SAY_GROWL, react(b, b->annoy < 7 ? CAT_ANGRY : b->annoy < 10 ? CAT_FURIOUS : CAT_RAGE, 4);
}
void brain_play(brain_t *b)
{
    if (!touched(b)) return;
    b->fun = clamp01(b->fun + 0.08f), b->love = clamp01(b->love + 0.04f), b->energy = clamp01(b->energy - 0.01f), b->annoy = 0;
    if (b->strokes < UINT16_MAX) b->strokes++; /* 陪玩和抚摸一样让它更黏人 */
}
void brain_steps(brain_t *b, checkin_t *c, uint32_t n)
{
    ck_steps(c, n);
    uint32_t s = b->hour_steps + n;
    b->hour_steps = s > UINT16_MAX ? UINT16_MAX : (uint16_t)s;
    if (n) moved(b);
    if (s >= 3000) b->active_hours |= 1u << hour_of(b->now);
}
void brain_workout(brain_t *b, int kind)
{
    if (kind < 0 || kind >= CK_EX_COUNT) { b->workout = -1; return; }
    b->workout = (int8_t)kind, b->workout_seen = b->now, b->nag = 0, b->asleep = b->napping = false;
    moved(b);
}
void brain_exercise(brain_t *b, checkin_t *c, int kind, uint16_t amount)
{
    if (kind < 0 || kind >= CK_EX_COUNT || !amount) return;
    ck_exercise(c, kind, amount);
    b->likes[kind] += (float)amount / (float)(c->goal_ex[kind] ? c->goal_ex[kind] : 1);
    b->active_hours |= 1u << hour_of(b->now), b->workout_seen = b->now;
    moved(b);
}
