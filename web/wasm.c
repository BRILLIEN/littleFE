/* 网页预览的接口：和固件用同一份 face/ 代码 */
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
