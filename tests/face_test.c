/* 检查：只重画变化区域的结果必须和整屏重画逐像素相同；不越界；每种表情、外貌都能画。
   face_test sheet out.ppm 导出表情总表 */
#include "cat_face.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (CAT_S * CAT_S)
#define EXTRA (WEAR_COUNT - 1 + 2 + 4) /* 总表末尾：配饰、特殊花纹、四个年龄 */
static uint16_t bg[N], a[N + 2], b[N];
static cat_t c;
static int fails, n;
#define OK(x) (n++, (x) ? 0 : (fails++, printf("FAIL %d %s mood=%s\n", __LINE__, #x, cat_mood_name(c.mood))))

static int sheet(const char *path)
{
    enum { W = 8, H = 9, T = 233 };
    uint8_t *o = calloc(W * T * H * T, 3);
    for (int i = 0; i < CAT_MOODS + cat_preset_count + EXTRA; i++) {
        cat_rect_t r[CAT_RECTS];
        int x = i - CAT_MOODS - cat_preset_count;
        cat_look_t l = cat_presets[i < CAT_MOODS || x >= 0 ? 0 : i - CAT_MOODS].look;
        if (x >= 0 && x < WEAR_COUNT - 1) l.wear = (uint8_t)(x + 1);
        else if (x >= WEAR_COUNT - 1 && x < WEAR_COUNT + 1) l.pattern = (uint8_t)(CAT_HEARTS + x - WEAR_COUNT + 1);
        else if (x >= 0) l.stage = (uint8_t)(x - WEAR_COUNT - 1);
        cat_init(&c, bg, &l, 7);
        cat_set_mood(&c, i < CAT_MOODS ? i : CAT_NEUTRAL), cat_snap(&c);
        c.t = 1.2f;
        if (i == CAT_WORKOUT) cat_set_ring(&c, .7f);
        if (i == CAT_PROUD) cat_set_ring(&c, 1);
        cat_render(&c, a, r);
        for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) {
            int s[3] = {0};
            for (int k = 0; k < 4; k++) { int v = a[(y * 2 + k / 2) * CAT_S + x * 2 + k % 2]; s[0] += (v >> 11) << 3, s[1] += (v >> 5 & 63) << 2, s[2] += (v & 31) << 3; }
            for (int k = 0; k < 3; k++) o[((i / W * T + y) * W * T + i % W * T + x) * 3 + k] = (uint8_t)(s[k] / 4);
        }
    }
    FILE *f = fopen(path, "wb");
    if (!f) return 1;
    fprintf(f, "P6 %d %d 255\n", W * T, H * T), fwrite(o, 3, W * T * H * T, f), fclose(f), free(o);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "sheet")) return sheet(argv[2]);
    cat_rect_t r[CAT_RECTS];
    long area = 0, frames = 0;
    a[N] = a[N + 1] = 0xBEEF;
    cat_init(&c, bg, &cat_presets[0].look, 42);
    OK(cat_render(&c, a, r) == 1 && r[0].x1 == CAT_S);
    for (int i = 0; i < CAT_MOODS * 2; i++) {
        cat_set_mood(&c, i * 17 % CAT_MOODS);
        if (i % 15 == 14) { cat_look_t l = c.look; l.wear = (uint8_t)(i / 15 % 2 ? WEAR_NONE : WEAR_GLASSES), l.stage = (uint8_t)(i / 15 % 4); cat_set_look(&c, &l); }
        if (i % 9 == 4) cat_set_ring(&c, i / 100.0f);
        if (i % 9 == 7) cat_set_ring(&c, -1);
        if (i % 5 == 0) cat_look_at(&c, i % 2 ? 1 : -1, i % 3 ? 1 : -1, .4f);
        for (int k = 0; k < 24; k++) {
            cat_tick(&c, 1 / 30.0f);
            int m = cat_render(&c, a, r);
            OK(m <= CAT_RECTS);
            for (int j = 0; j < m; j++) OK(r[j].x0 >= 0 && r[j].y0 >= 0 && r[j].x1 <= CAT_S && r[j].y1 <= CAT_S && r[j].x0 < r[j].x1);
            if (c.ring < 0) { frames++; for (int j = 0; j < m; j++) area += (r[j].x1 - r[j].x0) * (r[j].y1 - r[j].y0); }
            cat_t full = c;
            full.all = true;
            cat_render(&full, b, r);
            OK(!memcmp(a, b, sizeof b));
        }
    }
    OK(a[N] == 0xBEEF && a[N + 1] == 0xBEEF);
    for (int i = 0; i < cat_preset_count; i++) cat_set_look(&c, &cat_presets[i].look), OK(cat_render(&c, a, r) == 1);
    cat_set_away(&c, true), cat_set_ring(&c, .4f), cat_render(&c, a, r);
    cat_t full = c;
    full.all = true, cat_render(&full, b, r), OK(!memcmp(a, b, sizeof b));
    cat_set_away(&c, false), cat_set_ring(&c, -1), OK(cat_render(&c, a, r) == 1);
    cat_look_t bad;
    memset(&bad, 0xFF, sizeof bad); /* 蓝牙传来的坏数据也不能越界 */
    cat_set_look(&c, &bad), cat_render(&c, a, r);
    memset(&bad, 0, sizeof bad), cat_set_look(&c, &bad), cat_render(&c, a, r);
    OK(a[N] == 0xBEEF);
    printf("%d checks, %d failed; 平均每帧重画 %ld%% 屏幕\n", n, fails, area * 100 / frames / N);
    return fails != 0;
}
