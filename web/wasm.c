/* 网页预览的接口：和固件用同一份 face/ 代码 */
#include "brain.h"
#include "cat_face.h"
#define API(n) __attribute__((export_name(#n))) n
static uint16_t bg[CAT_S * CAT_S], fb[CAT_S * CAT_S];
static uint32_t rgba[CAT_S * CAT_S];
static uint32_t look[12];
static cat_t cat;
static cat_look_t unpack(void)
{
    const uint32_t *v = look;
    return (cat_look_t){v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], (uint8_t)v[8], (uint8_t)v[9], (uint8_t)v[10], (uint8_t)v[11]};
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
    const uint32_t v[12] = {l->fur, l->cap, l->belly, l->nose, l->line, l->whisker, l->blush, l->iris, l->pattern, l->eye_size, l->pupil, l->whiskers};
    for (int k = 0; k < 12; k++) look[k] = v[k];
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
void API(b_start)(double now, uint32_t seed) { ck_init(&ck, (int32_t)(now / 86400)), brain_init(&brain, (int64_t)now, seed); }
void API(b_step)(double secs) { brain_update(&brain, &ck, brain.now + (int64_t)secs); }
int API(b_say)(void) { return brain_say(&brain); }
double API(b_now)(void) { return (double)brain.now; }
void API(b_show)(void) /* 把脑子的决定交给脸 */
{
    brain_get(&brain, &ck, &out);
    cat_set_away(&cat, out.away), cat_set_mood(&cat, out.mood), cat_set_ring(&cat, out.ring);
}
void API(b_home)(void) { cat_set_away(&cat, 0), cat_set_ring(&cat, -1); }
int API(b_mood)(void) { return out.mood; }
int API(b_why)(void) { return out.why; }
int API(b_suggest)(void) { return out.suggest; }
int API(b_trait)(void) { return brain_trait(&brain); }
int API(b_usual)(void) { return brain_usual_hour(&brain); }
int API(b_asleep)(void) { return brain.asleep; }
void API(b_stroke)(void) { brain_stroke(&brain); }
void API(b_poke)(void) { brain_poke(&brain); }
void API(b_steps)(int n) { brain_steps(&brain, &ck, (uint32_t)n); }
void API(b_exercise)(int k, int n) { brain_exercise(&brain, &ck, k, (uint16_t)n); }
int API(b_rest)(void) { return ck_rest(&ck); }
int API(b_today_steps)(void) { return (int)ck_day_steps(&ck, ck.today); }
float API(b_progress)(void) { return ck_progress(&ck); }
int API(b_streak)(void) { return ck_streak(&ck); }
int API(b_misses)(void) { return ck_misses(&ck); }
int API(b_day)(int back) { int32_t d = ck.today - back; return d < ck.start ? -1 : ck_is_done(&ck, d) ? 1 : ck_is_rest(&ck, d) ? 2 : 0; }
