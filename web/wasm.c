/* 网页预览的接口：和固件用同一份 face/ 代码 */
#include "brain.h"
#include "cat_face.h"
#include "growth.h"
#include "pet.h"
#define API(n) __attribute__((export_name(#n))) n
static uint16_t bg[CAT_S * CAT_S], fb[CAT_S * CAT_S];
static uint32_t rgba[CAT_S * CAT_S];
#define LOOK 13
static uint32_t look[LOOK]; /* 顺序同 cat_look_t */
static growth_t grow;
static cat_t cat;
static cat_look_t unpack(void)
{
    const uint32_t *v = look;
    return (cat_look_t){v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], (uint8_t)v[8], (uint8_t)v[9], (uint8_t)v[10], (uint8_t)v[11], (uint8_t)v[12]};
}
uint32_t *API(look_ptr)(void) { return look; }
uint32_t *API(pixels)(void) { return rgba; }
int API(presets)(void) { return cat_preset_count; }
int API(moods)(void) { return CAT_MOODS; }
const char *API(mood_name)(int i) { return cat_mood_name(i); }
const char *API(preset_name)(int i) { return cat_presets[i].name; }
void API(preset)(int i) /* 填进 look，不生效 */
{
    const cat_look_t *l = &cat_presets[i].look;
    const uint32_t v[LOOK] = {l->fur, l->cap, l->belly, l->nose, l->line, l->whisker, l->blush, l->iris, l->pattern, l->eye_size, l->pupil, l->whiskers, look[12]}; /* 配饰不属于毛色，保留 */
    for (int k = 0; k < LOOK; k++) look[k] = v[k];
}
void API(start)(uint32_t seed) { cat_look_t l = unpack(); cat_init(&cat, bg, &l, seed); }
void API(apply)(void) { cat_look_t l = unpack(); cat_set_look(&cat, &l); }
void API(mood)(int m) { cat_set_mood(&cat, m); }
void API(look_at)(float x, float y, float s) { cat_look_at(&cat, x, y, s); }
void API(ring)(float p) { cat_set_ring(&cat, p); }
int API(frame)(float dt) /* 返回重画的像素数 */
{
    cat_rect_t r[CAT_RECTS];
    int n = 0;
    cat_tick(&cat, dt);
    int m = cat_render(&cat, fb, r);
    for (int i = 0; i < m; i++)
        for (int y = r[i].y0; y < r[i].y1; y++)
            for (int x = r[i].x0; x < r[i].x1; x++, n++) {
                uint32_t v = fb[y * CAT_S + x], R = v >> 11, G = v >> 5 & 63, B = v & 31;
                rgba[y * CAT_S + x] = 0xFF000000u | (B << 3 | B >> 2) << 16 | (G << 2 | G >> 4) << 8 | (R << 3 | R >> 2);
            }
    return n;
}

/* ---------- 过日子 ---------- */
static brain_t brain;
static checkin_t ck;
static brain_out_t out;
void API(b_start)(double now, uint32_t seed) { ck_init(&ck, (int32_t)(now / 86400)), brain_init(&brain, (int64_t)now, seed), growth_init(&grow, (int32_t)(now / 86400), seed ^ 0x5bd1e995u); }
void API(b_step)(double secs) { brain_update(&brain, &ck, brain.now + (int64_t)secs); }
int API(b_say)(void) { return brain_say(&brain); }
double API(b_now)(void) { return (double)brain.now; }
void API(b_show)(int over) /* over: 在小屋里玩时的表情，-1 用脑子的 */
 /* 把脑子的决定交给脸 */
{
    brain_get(&brain, &ck, &out);
    cat_set_away(&cat, out.away), cat_set_mood(&cat, over >= 0 && !out.away ? over : out.mood), cat_set_ring(&cat, out.ring);
}
void API(b_home)(void) { cat_set_away(&cat, 0), cat_set_ring(&cat, -1); }
int API(b_mood)(void) { return out.mood; }
int API(b_why)(void) { return out.why; }
int API(b_suggest)(void) { return out.suggest; }
int API(b_trait)(void) { return brain_trait(&brain); }
int API(b_usual)(void) { return brain_usual_hour(&brain); }
int API(b_asleep)(void) { return brain.asleep; }
void API(b_stroke)(void) { if (!brain.away) growth_stroke(&grow, ck.today); brain_stroke(&brain); }
void API(b_poke)(void) { brain_poke(&brain); }
void API(b_steps)(int n) { brain_steps(&brain, &ck, (uint32_t)n); }
void API(b_exercise)(int k, int n) { brain_exercise(&brain, &ck, k, (uint16_t)n); }
int API(b_rest)(void) { return ck_rest(&ck); }
int API(b_today_steps)(void) { return (int)ck_day_steps(&ck, ck.today); }
float API(b_progress)(void) { return ck_progress(&ck); }
int API(b_streak)(void) { return ck_streak(&ck); }
int API(b_misses)(void) { return ck_misses(&ck); }
int API(b_day)(int back) { int32_t d = ck.today - back; return d < ck.start ? -1 : ck_is_done(&ck, d) ? 1 : ck_is_rest(&ck, d) ? 2 : 0; }

/* ---------- 成长 ---------- */
static grow_event_t ev;
int API(g_event)(void) /* 反复调用直到返回 0 */
{
    ev = growth_update(&grow, &ck, !brain.asleep && !brain.away);
    if (ev.kind == GROW_LEVEL) brain_show(&brain, CAT_LOVE, 60);
    else if (ev.kind == GROW_GIFT)
        brain_show(&brain, CAT_HAPPY, 60);
    return ev.kind;
}
int API(g_id)(void) { return ev.id; }
int API(g_fresh)(void) { return ev.fresh; }
int API(g_points)(void) { return (int)grow.points; }
int API(g_total)(void) { return grow.total; }
int API(g_level)(void) { return growth_level(&grow); }
int API(g_level_at)(int l) { return (int)growth_level_at(l); }
int API(g_features)(void) { return FE_COUNT; }
const char *API(g_feature_name)(int i) { return features[i].name; }
int API(g_feature)(int i) { return growth_feature(&grow, i); }
int API(g_gifts)(void) { return GIFTS; }
const char *API(g_gift_name)(int i) { return gift_list[i].name; }
int API(g_gift_tier)(int i) { return gift_list[i].tier; }
int API(g_gift)(int i) { return grow.gifts[i]; }
int API(g_unlocks)(void) { return UN_COUNT; }
const char *API(g_unlock_name)(int i) { return unlocks[i].name; }
int API(g_unlock_by)(int i) { return unlocks[i].by; }
int API(g_unlock_n)(int i) { return unlocks[i].n; }
int API(g_have)(int i) { return growth_have(&grow, i); }
int API(g_unlocked)(int i) { return growth_unlocked(&grow, i); }
int API(b_play)(void) { brain_play(&brain); return growth_play(&grow, ck.today); }

/* ---------- 手机版：设置和存档 ---------- */
int API(cfg)(int k) { const brain_cfg_t *c = &brain.cfg; return k == 0 ? c->quiet_from : k == 1 ? c->quiet_to : k == 2 ? c->evening : k == 3 ? c->sit_min : (int)ck.goal_steps; }
void API(cfg_set)(int k, int v)
{
    brain_cfg_t *c = &brain.cfg;
    if (k == 4) { ck.goal_steps = (uint32_t)v; return; }
    *(k == 0 ? &c->quiet_from : k == 1 ? &c->quiet_to : k == 2 ? &c->evening : &c->sit_min) = (uint8_t)v;
}
int API(b_phone)(int mins) { return ck_phone(&ck, ck.today, ck_day_steps(&ck, ck.today), (uint16_t)mins); } /* 健康 App 记下的一次运动 */
int API(b_ex)(int k) { return ck.detail[ck.today % CK_DETAIL].ex[k]; }
static save_t save;
int API(save_size)(void) { return sizeof save; }
uint8_t *API(save_ptr)(void) { return (uint8_t *)&save; }
void API(save_put)(void) { save_pack(&save, &brain, &ck, &grow); }
int API(save_get)(void) /* 存档对不上就不用，返回 0 */
{
    if (!save_ok(&save)) return 0;
    brain = save.b, ck = save.c, grow = save.g;
    return 1;
}
uint32_t API(save_sum)(void) { return save_crc(&save, sizeof save); }
int API(b_act)(int a, int x, int y) { return pet_act(&brain, &ck, &grow, a, x, y); }
int API(b_start_day)(void) { return ck.start; }

/* ---------- 模拟的板子：和固件跑同一份 core/pet.c。页面另开一个 wasm 实例来当它 ---------- */
static pet_t pet;
static uint8_t box[8192], in[256]; /* 发件箱：[长度][一帧]... */
static int box_n;
static void post(void *ctx, const uint8_t *f, int n)
{
    (void)ctx;
    if (box_n + n + 1 > (int)sizeof box) return;
    box[box_n++] = (uint8_t)n, memcpy(box + box_n, f, (size_t)n), box_n += n;
}
void API(p_start)(double local, uint32_t seed) { pet_init(&pet, look, post, 0), pet_set_time(&pet, (int64_t)local), pet_born(&pet, seed), pet.battery = 82; }
void API(p_tick)(double ms) { pet_tick(&pet, (int64_t)ms), pet_show(&pet, &cat); }
void API(p_up)(int max) { pet_link_up(&pet, max); }
void API(p_down)(void) { pet_link_down(&pet), box_n = 0; }
uint8_t *API(p_in)(void) { return in; }
void API(p_rx)(int n) { pet_rx(&pet, in, n); }
uint8_t *API(p_box)(void) { return box; }
int API(p_take)(void) { int n = box_n; box_n = 0; return n; } /* 取走后，在下一次调用前读完 */
void API(p_boot)(void) { if (pet.asking) pet_confirm(&pet); }
void API(p_shake)(void) { pet_shake(&pet); }
void API(p_aim)(float x, float y) { pet_aim(&pet, x, y); }
void API(p_touch)(int act) { pet_touch(&pet, act); }
int API(p_state)(void) { return pet.where | pet.asking << 2 | pet.wand << 3; }
int API(p_steps)(void) { return (int)ck_day_steps(&pet.c, pet.c.today); }
