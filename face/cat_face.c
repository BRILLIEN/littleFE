#include "cat_face.h"
#include <math.h>
#include <string.h>

const cat_pose_t *cat_mood_pose(int mood); /* cat_moods.c */

/* 逐像素的循环里只用加、乘和比较：ESP32-S3 的开方和除法很慢，都提到循环外 */
#define EYE_X 113.0f /* 眼睛离中线 */
#define EYE_Y 246.0f
#define EYE_R 91.0f   /* 竖半径；眼睛是竖椭圆 */
#define EYE_W 0.88f   /* 宽和高的比 */
#define C (CAT_S / 2.0f)
#define NOSE_Y 318.0f
#define MOUTH_Y 334.0f
#define LINE_W 9.0f

static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static float cov01(float v) { return v <= 0 ? 0 : v >= 1 ? 1 : v; }
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float minf(float a, float b) { return a < b ? a : b; }
static float maxf(float a, float b) { return a > b ? a : b; }
static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

/* ---------- 颜色 ---------- */
typedef struct { int r, g, b; } rgb_t;
static rgb_t hex(uint32_t c) { return (rgb_t){(int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255)}; }
static uint16_t pack(int r, int g, int b) { return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
static rgb_t rgb_mix(rgb_t a, rgb_t b, float t)
{
    int k = (int)(t * 256);
    return (rgb_t){a.r + ((b.r - a.r) * k >> 8), a.g + ((b.g - a.g) * k >> 8), a.b + ((b.b - a.b) * k >> 8)};
}
static void put(uint16_t *px, rgb_t c, float a)
{
    int k = (int)(a * 256 + 0.5f);
    if (k <= 0) return;
    if (k >= 256) { *px = pack(c.r, c.g, c.b); return; }
    int v = *px, r = v >> 11, g = v >> 5 & 63, b = v & 31;
    r = r << 3 | r >> 2, g = g << 2 | g >> 4, b = b << 3 | b >> 2;
    *px = pack(r + ((c.r - r) * k >> 8), g + ((c.g - g) * k >> 8), b + ((c.b - b) * k >> 8));
}

/* ---------- 毛色底图（换外貌时算一次） ---------- */
static float ell(float x, float y, float cx, float cy, float rx, float ry) /* 椭圆覆盖率，边缘一像素过渡 */
{
    float dx = (x - cx) / rx, dy = (y - cy) / ry, f = dx * dx + dy * dy, g = 2 * sqrtf(dx * dx / (rx * rx) + dy * dy / (ry * ry));
    return g < 1e-6f ? 1 : cov01((1 - f) / g + 0.5f);
}
static float bar(float x, float y, float ax, float ay, float bx, float by, float w)
{
    float dx = bx - ax, dy = by - ay, t = clampf(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0, 1);
    float ex = x - ax - dx * t, ey = y - ay - dy * t;
    return cov01(w / 2 - sqrtf(ex * ex + ey * ey) + 0.5f);
}

/* 不随表情动的配饰，直接画进底图；眼镜跟着眼睛走，另画 */
static rgb_t wear(int what, rgb_t p, float x, float y)
{
    const rgb_t red = {226, 66, 52}, white = {255, 255, 255}, gold = {255, 205, 64}, dark = {150, 96, 20};
    float dx = x - C;
    switch (what) {
    case WEAR_BAND: { /* 横过额头 */
        float d = y - (74 - dx * dx * 0.0006f);
        p = rgb_mix(p, red, cov01(21 - fabsf(d) + 0.5f)), p = rgb_mix(p, white, cov01(5 - fabsf(d) + 0.5f));
        break;
    }
    case WEAR_BELL: { /* 下沿一圈项圈，中间一个铃铛 */
        float d = y - (424 - dx * dx * 0.0011f);
        p = rgb_mix(p, red, cov01(11 - fabsf(d) + 0.5f));
        p = rgb_mix(p, dark, ell(x, y, C, 430, 27, 27)), p = rgb_mix(p, gold, ell(x, y, C, 430, 23, 23));
        p = rgb_mix(p, dark, bar(x, y, C - 20, 428, C + 20, 428, 5)), p = rgb_mix(p, dark, maxf(ell(x, y, C, 440, 5, 5), bar(x, y, C, 440, C, 452, 4)));
        break;
    }
    case WEAR_FLOWER: /* 左上角 */
        for (int i = 0; i < 5; i++) p = rgb_mix(p, (rgb_t){255, 142, 172}, ell(x, y, 112 + 21 * sinf(i * 1.2566f), 82 - 21 * cosf(i * 1.2566f), 15, 15));
        p = rgb_mix(p, gold, ell(x, y, 112, 82, 11, 11));
        break;
    case WEAR_STICKER: { /* 脸颊下方的五角星 */
        float ax = x - 344, ay = y - 372, on = 1;
        for (int i = 0, in = 0; i < 5; i++) { /* 在五条边里至少四条的内侧 */
            in += ax * sinf(i * 1.2566f) + ay * cosf(i * 1.2566f) < 10;
            if (i == 4) on = in >= 4;
        }
        if (on > 0 && ax * ax + ay * ay < 30 * 30) p = rgb_mix(p, gold, on);
        break;
    }
    case WEAR_CROWN: { /* 头顶正中 */
        float ax = fabsf(dx), peak = ax < 28 ? 30 + ax * 1.1f : 30 + (56 - ax) * 1.1f;
        if (ax < 57) p = rgb_mix(p, gold, cov01(y - peak + 0.5f) * cov01(84 - y + 0.5f) * cov01(56 - ax + 0.5f));
        p = rgb_mix(p, gold, maxf(ell(ax, y, 0, 27, 7, 7), ell(ax, y, 55, 27, 7, 7)));
        p = rgb_mix(p, red, maxf(ell(ax, y, 0, 70, 7, 7), ell(ax, y, 34, 70, 5, 5)));
        break;
    }
    }
    return p;
}

/* 只有纯色色块：脸、头顶、下半脸，再加花纹 */
static void paint_bg(cat_t *c)
{
    const cat_look_t *l = &c->look;
    const rgb_t fur = hex(l->fur), cap = hex(l->cap), belly = hex(l->belly);
    for (int yi = 0; yi < CAT_S; yi++)
        for (int xi = 0; xi < CAT_S; xi++) {
            float x = xi + 0.5f, y = yi + 0.5f, sx = fabsf(x - C);
            uint16_t *px = &c->bg[yi * CAT_S + xi];
            if (sx * sx + (y - C) * (y - C) > (C + 1) * (C + 1)) { *px = 0; continue; }
            rgb_t p = fur;
            if (l->pattern == CAT_CALICO) {
                p = rgb_mix(p, (rgb_t){236, 150, 66}, ell(x, y, 78, 84, 150, 132));
                p = rgb_mix(p, (rgb_t){62, 54, 56}, ell(x, y, 410, 92, 128, 140));
            } else if (l->pattern == CAT_TABBY) {
                p = rgb_mix(p, cap, bar(sx, y, 0, -10, 0, 92, 26));
                p = rgb_mix(p, cap, bar(sx, y, 58, -10, 48, 72, 24));
                p = rgb_mix(p, cap, bar(sx, y, 240, 300, 204, 306, 18));
                p = rgb_mix(p, cap, bar(sx, y, 226, 340, 190, 338, 18));
            } else if (l->pattern == CAT_HEARTS || l->pattern == CAT_STARRY) {
                static const float at[][3] = {{96, 74, 13}, {160, 34, 10}, {236, 62, 15}, {306, 28, 10}, {368, 78, 13}, {28, 190, 11}, {440, 190, 11}, {233, 134, 8}, {40, 280, 9}, {428, 282, 9}};
                bool star = l->pattern == CAT_STARRY;
                if (star) p = rgb_mix(p, cap, cov01((150 - sx * sx * 0.002f - y) * 0.8f + 0.5f));
                for (unsigned i = 0; i < sizeof at / sizeof at[0]; i++) {
                    float ax = x - at[i][0], ay = y - at[i][1], r = at[i][2];
                    if (fabsf(ax) > r * 1.6f || fabsf(ay) > r * 1.6f) continue;
                    float m = fabsf(ax) / r, n = fabsf(ay) / r;
                    float on = star ? cov01((1 - m - n - 5 * m * n) * r * 0.7f + 0.5f)
                                    : maxf(ell(fabsf(ax), ay, r * 0.46f, -r * 0.3f, r * 0.52f, r * 0.5f), cov01(r * 0.8f - ay - fabsf(ax) * 0.95f + 0.5f) * cov01(ay + r * 0.2f + 0.5f));
                    p = rgb_mix(p, star ? (rgb_t){255, 236, 150} : hex(l->blush), on);
                }
            } else if (l->pattern == CAT_BLAZE) { /* 额头一小撮，水滴形，尖朝上 */
                float t = (y - 90) / 46;
                if (t > 0 && t < 1) p = rgb_mix(p, cap, cov01(34 * t * sqrtf(1 - t) - sx + 0.5f));
            } else { /* 头顶色块，中间垂下一个圆尖 */
                float t = clampf(1 - sx / 78, 0, 1), edge = 84 - sx * sx * 0.0011f + 50 * t * t * (3 - 2 * t);
                p = rgb_mix(p, cap, cov01((edge - y) * 0.8f + 0.5f));
            }
            p = rgb_mix(p, belly, ell(x, y, C, 462, 128, 136));
            p = wear(l->wear, p, x, y);
            *px = pack(p.r, p.g, p.b);
        }
}

/* 离家出走：空空的底色上一张歪着的字条，画着猫爪印。文字由上层叠加 */
static void paint_nest(cat_t *c)
{
    const rgb_t back = {43, 52, 70}, paw = {111, 125, 148}, bed = {79, 109, 143}, pad = {223, 232, 238}, dent = {195, 208, 218};
    static const int16_t track[4][2] = {{-83, -113}, {-28, -145}, {29, -117}, {85, -149}}, toe[4][2] = {{-11, -15}, {-4, -10}, {4, -10}, {11, -15}};
    bool wand = c->away == CAT_SCENE_WAND;
    for (int yi = 0; yi < CAT_S; yi++)
        for (int xi = 0; xi < CAT_S; xi++) {
            float x = xi + 0.5f - C, y = yi + 0.5f - C, m = 0;
            uint16_t *px = &c->bg[yi * CAT_S + xi];
            if (x * x + y * y > (C + 1) * (C + 1)) { *px = 0; continue; }
            rgb_t p = back;
            if (!wand && y < -90) /* 一串爪印，通向屏幕外 */
                for (int i = 0; i < 4; i++) {
                    float u = x - track[i][0], v = y - track[i][1];
                    if (fabsf(u) > 20 || fabsf(v) > 26) continue;
                    m = maxf(m, ell(u, v, 0, 0, 11, 9));
                    for (int k = 0; k < 4; k++) m = maxf(m, ell(u, v, toe[k][0], toe[k][1], 4, 5));
                }
            p = rgb_mix(p, paw, m);
            p = rgb_mix(p, bed, ell(x, y, 0, 67, 170, 72)), p = rgb_mix(p, pad, ell(x, y, 0, 51, 138, 48)), p = rgb_mix(p, dent, ell(x, y, 0, 61, 76, 22));
            if (wand) { /* 三根羽毛挂在线上 */
                p = rgb_mix(p, (rgb_t){255, 255, 255}, bar(x, y, 0, -240, 0, -70, 3));
                p = rgb_mix(p, (rgb_t){226, 86, 111}, ell(x, y, -24, -22, 21, 56)), p = rgb_mix(p, (rgb_t){255, 211, 77}, ell(x, y, 24, -22, 21, 56));
                p = rgb_mix(p, (rgb_t){74, 163, 223}, ell(x, y, 0, -12, 21, 62));
            }
            *px = pack(p.r, p.g, p.b);
        }
}
static void paint_note(cat_t *c)
{
    const rgb_t back = rgb_mix(hex(c->look.cap), (rgb_t){20, 18, 24}, 0.45f), shade = rgb_mix(back, (rgb_t){0, 0, 0}, 0.3f);
    const rgb_t paper = {255, 250, 236}, ink = {59, 34, 20}, tape = hex(c->look.belly);
    for (int yi = 0; yi < CAT_S; yi++)
        for (int xi = 0; xi < CAT_S; xi++) {
            float dx = xi + 0.5f - C, dy = yi + 0.5f - C;
            uint16_t *px = &c->bg[yi * CAT_S + xi];
            if (dx * dx + dy * dy > (C + 1) * (C + 1)) { *px = 0; continue; }
            float x = dx * 0.9962f + dy * 0.0872f, y = dy * 0.9962f - dx * 0.0872f; /* 歪 5 度 */
            rgb_t p = back;
#define RECT(cx, cy, w, h) (cov01((w) - fabsf(x - (cx)) + 0.5f) * cov01((h) - fabsf(y - (cy)) + 0.5f))
            p = rgb_mix(p, shade, RECT(8, 14, 118, 128));
            p = rgb_mix(p, paper, RECT(0, 4, 118, 128));
            p = rgb_mix(p, tape, RECT(0, -124, 36, 13));
            p = rgb_mix(p, ink, bar(x, y, -78, -78, 40, -78, 8)), p = rgb_mix(p, ink, bar(x, y, -78, -50, 74, -50, 8)), p = rgb_mix(p, ink, bar(x, y, -78, -22, 6, -22, 8));
            float paw = ell(x, y, 44, 84, 25, 20); /* 签名：爪印 */
            paw = maxf(paw, maxf(ell(x, y, 13, 62, 9, 12), ell(x, y, 33, 48, 9, 13)));
            paw = maxf(paw, maxf(ell(x, y, 56, 48, 9, 13), ell(x, y, 76, 62, 9, 12)));
            p = rgb_mix(p, hex(c->look.nose), paw);
            *px = pack(p.r, p.g, p.b);
        }
}

/* ---------- 画各个部件，都只画在 k 之内 ---------- */
typedef struct { uint16_t *fb; cat_rect_t k; const cat_look_t *l; } ctx_t;

static cat_rect_t box(float x0, float y0, float x1, float y1)
{
    return (cat_rect_t){(int16_t)imax(0, (int)floorf(x0) - 1), (int16_t)imax(0, (int)floorf(y0) - 1),
                        (int16_t)imin(CAT_S, (int)ceilf(x1) + 1), (int16_t)imin(CAT_S, (int)ceilf(y1) + 1)};
}
static cat_rect_t cut(cat_rect_t a, cat_rect_t b)
{
    return (cat_rect_t){(int16_t)imax(a.x0, b.x0), (int16_t)imax(a.y0, b.y0), (int16_t)imin(a.x1, b.x1), (int16_t)imin(a.y1, b.y1)};
}
static bool empty(cat_rect_t r) { return r.x0 >= r.x1 || r.y0 >= r.y1; }

#define EACH_PIXEL(r)                                                                                                        \
    for (int yi = (r).y0; yi < (r).y1; yi++)                                                                                 \
        for (int xi = (r).x0; xi < (r).x1; xi++)
#define PX (&g->fb[yi * CAT_S + xi])

/* 折线描边，圆头 */
typedef struct { float x, y, dx, dy, inv; } seg_t;
static void stroke(const ctx_t *g, const float (*pt)[2], int n, float w, rgb_t col)
{
    seg_t s[32];
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, r = w / 2, r2 = r * r, k = 1 / w;
    for (int i = 0; i < n; i++) {
        x0 = minf(x0, pt[i][0]), x1 = maxf(x1, pt[i][0]), y0 = minf(y0, pt[i][1]), y1 = maxf(y1, pt[i][1]);
        if (i + 1 == n) break;
        float dx = pt[i + 1][0] - pt[i][0], dy = pt[i + 1][1] - pt[i][1], len = dx * dx + dy * dy;
        s[i] = (seg_t){pt[i][0], pt[i][1], dx, dy, len > 0 ? 1 / len : 0};
    }
    cat_rect_t b = cut(box(x0 - r, y0 - r, x1 + r, y1 + r), g->k);
    EACH_PIXEL(b) {
        float x = xi + 0.5f, y = yi + 0.5f, best = 1e9f;
        for (int i = 0; i + 1 < n; i++) {
            float ex = x - s[i].x, ey = y - s[i].y, t = cov01((ex * s[i].dx + ey * s[i].dy) * s[i].inv);
            ex -= s[i].dx * t, ey -= s[i].dy * t;
            best = minf(best, ex * ex + ey * ey);
        }
        float a = (r2 - best) * k + 0.5f;
        if (a > 0) put(PX, col, cov01(a));
    }
}
static int quad(float (*o)[2], int n, float ax, float ay, float bx, float by, float cx, float cy) /* 二次曲线接在 o 后面 */
{
    for (int i = n ? 1 : 0; i <= 8; i++) {
        float t = i / 8.0f, u = 1 - t;
        o[n][0] = u * u * ax + 2 * u * t * bx + t * t * cx, o[n][1] = u * u * ay + 2 * u * t * by + t * t * cy, n++;
    }
    return n;
}

static void draw_glyph(const ctx_t *g, const cat_item_t *it)
{
    const float *p = it->p, cx = p[0], cy = p[1], a = p[2], squash = 1 - p[4], side = p[12];
    const rgb_t line = hex(g->l->line);
    float pt[27][2];
    int n = 0;
    if ((int)p[11] == EYE_BEAD) { /* 豆豆眼 */
        float rx = a * 0.27f, ry = maxf(3, a * 0.33f * squash), ix = 1 / (rx * rx), iy = 1 / (ry * ry), k = minf(rx, ry) / 2;
        cat_rect_t b = cut(box(cx + p[9] - rx - 1, cy + p[10] - ry - 1, cx + p[9] + rx + 1, cy + p[10] + ry + 1), g->k);
        EACH_PIXEL(b) {
            float x = xi + 0.5f - cx - p[9], y = yi + 0.5f - cy - p[10];
            put(PX, line, cov01((1 - x * x * ix - y * y * iy) * k + 0.5f));
        }
        return;
    }
    if ((int)p[11] == EYE_SQUEEZE) { /* > < */
        float w = a * 0.5f, h = a * 0.42f * squash;
        pt[0][0] = cx + side * w, pt[0][1] = cy - h, pt[1][0] = cx - side * w, pt[1][1] = cy, pt[2][0] = cx + side * w, pt[2][1] = cy + h;
        n = 3;
    } else
        for (n = 0; n < 27; n++) { /* 螺旋 */
            float t = n / 26.0f, r = 3 + (a * 0.7f - 3) * t, w = side * (t * 14.5f - p[13]);
            pt[n][0] = cx + r * cosf(w), pt[n][1] = cy + r * sinf(w) * squash;
        }
    stroke(g, (const float(*)[2])pt, n, n == 3 ? 15 : 9, line);
}

/* p: 0 中心x 1 中心y 2 半径 3 上眼皮 4 下眼皮 5 倾斜 6 弧度 7 瞳孔半宽 8 瞳孔半高 9,10 瞳孔偏移 11 画法 12 左-1右1 13 转角 */
static void draw_eye(const ctx_t *g, const cat_item_t *it)
{
    const float *p = it->p, side = p[12];
    const int kind = (int)p[11];
    if (kind >= EYE_BEAD) { draw_glyph(g, it); return; }
    /* 合眼时线条收短一些 */
    const float cx = p[0], cy = p[1], b = p[2], a = b * EYE_W * (1 - 0.2f * minf(p[3], p[4]));
    const float ia2 = 1 / (a * a), ib2 = 1 / (b * b), pw2 = 1 / (p[7] * p[7]), ph2 = 1 / (p[8] * p[8]), ps = minf(p[7], p[8]) / 2;
    const float px = cx + p[9], py = cy + p[10], h1 = minf(b * 0.17f, p[7] * 0.4f), hx0 = minf(b * 0.2f, p[7] * 0.4f), ih = 1 / (2 * h1), st = 1 / (b * 0.36f);
    const float hs = b * 0.72f, hc = hs / 2, ihs = 1 / hs; /* 爱心 = 斜放的方块加两个半圆 */
    const rgb_t line = hex(g->l->line), coat = hex(g->l->fur);
    /* 眼皮盖下来才有线。深色毛配浅色线条时，半睁的眼睛不描边，只有合上才画 */
    const bool pale = line.r + line.g + line.b > coat.r + coat.g + coat.b;
    const float shut = pale ? cov01((p[3] + p[4] - 1.6f) * 4) : 1, su = cov01(p[3] * 6) * shut, sl = cov01(p[4] * 6) * shut;
    const rgb_t iris = hex(g->l->iris), black = {24, 18, 18}, white = {255, 255, 255}, red = {240, 72, 96};
    float up[240], low[240], w[240];
    cat_rect_t k = cut(it->box, g->k);
    for (int xi = k.x0; xi < k.x1; xi++) {
        int i = xi - it->box.x0;
        float u = clampf((xi + 0.5f - cx) / a, -1, 1), bow = p[6] * (0.6f - u * u), lean = -side * u * p[5];
        up[i] = cy + mix(-(b + 12), bow, p[3]) + lean * minf(1, p[3] * 4);
        low[i] = cy + mix(b + 12, bow, p[4]) + lean * maxf(0, p[4] * 2 - 1);
        if (up[i] > low[i]) up[i] = low[i] = (up[i] + low[i]) / 2;
        w[i] = mix(LINE_W, 7, minf(p[3], p[4])) * (1 - 0.35f * u * u * u * u);
    }
    EACH_PIXEL(k) {
        int i = xi - it->box.x0;
        float x = xi + 0.5f, y = yi + 0.5f, dx = x - cx, dy = y - cy, in = cov01((1 - dx * dx * ia2 - dy * dy * ib2) * a * 0.5f + 0.5f);
        if (in <= 0) continue;
        float cu = cov01(y - up[i] + 0.5f), cl = cov01(low[i] - y + 0.5f);
        float vis = in * cu * cl * cov01(low[i] - up[i] - 1);
        if (vis > 0) {
            float qx = x - px, qy = y - py;
            rgb_t col;
            if (kind == EYE_HEART) {
                float t = b * 0.52f - qy, m = (t + qx) * 0.7071f, n = (t - qx) * 0.7071f; /* 从下尖沿两条边量 */
                float sq = cov01(m + 0.5f) * cov01(n + 0.5f) * cov01(hs - m + 0.5f) * cov01(hs - n + 0.5f);
                float c1 = cov01((hc * hc - (m - hs) * (m - hs) - (n - hc) * (n - hc)) * ihs + 0.5f), c2 = cov01((hc * hc - (m - hc) * (m - hc) - (n - hs) * (n - hs)) * ihs + 0.5f);
                col = rgb_mix(white, red, maxf(sq, maxf(c1, c2)));
            } else {
                col = rgb_mix(iris, black, cov01((1 - qx * qx * pw2 - qy * qy * ph2) * ps + 0.5f));
                float sx = qx + hx0, sy = qy + hx0 * 1.2f, hl;
                if (kind == EYE_STAR) {
                    float ax = fabsf(sx + 2) * st, ay = fabsf(sy + 2) * st; /* 四角星 */
                    hl = cov01((1 - ax - ay - 9 * ax * ay) * 9 + 0.5f);
                    sx = qx - b * 0.26f, sy = qy - b * 0.28f;
                    hl = maxf(hl, cov01((h1 * h1 * 0.4f - sx * sx - sy * sy) * ih * 1.6f + 0.5f));
                } else
                    hl = cov01((h1 * h1 - sx * sx - sy * sy) * ih + 0.5f);
                col = rgb_mix(col, white, hl);
            }
            put(PX, col, vis);
        }
        float lu = cov01(y - up[i] + w[i] + 0.5f) * cov01(up[i] - y + 1) * su, ll = cov01(y - low[i] + 1) * cov01(low[i] + w[i] - y + 0.5f) * sl;
        put(PX, line, in * maxf(lu, ll));
    }
}

/* p: 0 中心x 1 上下偏移 2 嘴角 3 张嘴 4 宽度倍数 */
static void draw_mouth(const ctx_t *g, const cat_item_t *it)
{
    const float *p = it->p, cx = p[0], oy = p[1], open = p[3], w = p[4], s = 1 + p[2], my = MOUTH_Y + oy;
    const rgb_t line = hex(g->l->line), nose = hex(g->l->nose);
    if (open >= 0.12f) { /* 张嘴：一块颜色，加一块舌头 */
        float a = mix(10, 25, minf(1, open * 1.5f)) * w, b = 8 + 36 * open, ia = 1 / (a * a), ib = 1 / (b * b), k = minf(a, b) / 2;
        float ta = a * 0.62f, tb = b * 0.36f, ty = my + b * 0.86f, ita = 1 / (ta * ta), itb = 1 / (tb * tb), tk = minf(ta, tb) / 2, bend = open * mix(-8, 8, s);
        cat_rect_t r = cut(box(cx - a, my - 9, cx + a, my + b), g->k);
        EACH_PIXEL(r) {
            float x = xi + 0.5f - cx, y = yi + 0.5f - my, d = maxf(0, y), t = yi + 0.5f - ty;
            float in = cov01((1 - x * x * ia - d * d * ib) * k + 0.5f) * cov01(y + x * x * ia * bend + 0.5f);
            if (in > 0) put(PX, rgb_mix((rgb_t){120, 34, 40}, (rgb_t){244, 128, 124}, cov01((1 - x * x * ita - t * t * itb) * tk + 0.5f)), in);
        }
    } else {
        float pt[20][2], ex = 16 * w, ey = mix(11, 4, s), qx = mix(10, 7, s) * w, qy = mix(-4, 14, s);
        int n = quad(pt, 0, cx - ex, my + ey, cx - qx, my + qy, cx, my);
        n = quad(pt, n, cx, my, cx + qx, my + qy, cx + ex, my + ey);
        stroke(g, (const float(*)[2])pt, n, 6.5f, line);
    }
    /* 鼻子：一个小圆角三角，没有描边 */
    float ny = NOSE_Y + oy;
    cat_rect_t r = cut(box(cx - 15, ny - 9, cx + 15, ny + 9), g->k);
    for (int yi = r.y0; yi < r.y1; yi++) {
        float y = (yi + 0.5f - ny) / 5.5f, wide = 1 / (8.5f * (1 - 0.45f * clampf(y, -1, 1))), y4 = y * y * y * y;
        for (int xi = r.x0; xi < r.x1; xi++) {
            float x = (xi + 0.5f - cx) * wide;
            put(PX, nose, cov01((1 - x * x - y4) * 4 + 0.5f));
        }
    }
}

/* p: 0 左-1右1 1 下垂 2 根数 */
static void draw_whiskers(const ctx_t *g, const cat_item_t *it)
{
    float s = it->p[0], d = it->p[1];
    int n = (int)it->p[2];
    for (int i = 0; i < n; i++) {
        float o = i - (n - 1) * 0.5f, y = 352 + o * 19, x = 150 - fabsf(o) * 4;
        const float pt[2][2] = {{C + s * x, y}, {C + s * (x + 42), y + o * 7 + d}};
        stroke(g, pt, 2, 6, hex(g->l->whisker));
    }
}

/* p: 0 中心x 1 浓度 */
static void draw_blush(const ctx_t *g, const cat_item_t *it)
{
    cat_rect_t r = cut(it->box, g->k);
    rgb_t c = hex(g->l->blush);
    EACH_PIXEL(r) {
        float x = (xi + 0.5f - it->p[0]) * (1 / 27.0f), y = (yi + 0.5f - 352) * (1 / 14.0f);
        put(PX, c, it->p[1] * cov01((1 - x * x - y * y) * 7 + 0.5f));
    }
}

/* p: 0 x 1 y 2 大小 */
static void draw_drop(const ctx_t *g, const cat_item_t *it)
{
    float s = it->p[2], is = 1 / (22 * s);
    if (s < 0.1f) return;
    cat_rect_t r = cut(it->box, g->k);
    EACH_PIXEL(r) {
        float x = xi + 0.5f - it->p[0], y = (yi + 0.5f - it->p[1]) * is, w = 14 * s * (y > 0 ? 1 : 1 + y * 0.95f); /* 上尖下圆 */
        if (w > 0) put(PX, (rgb_t){96, 190, 246}, cov01((w * w * (1 - (y > 0 ? y * y * 1.8f : 0)) - x * x) * is + 0.5f));
    }
}

/* p: 0 哪个符号 1 大小 */
static void draw_mark(const ctx_t *g, const cat_item_t *it)
{
    const float s = it->p[1], x = C + 92, y = 72;
    const rgb_t line = hex(g->l->line), red = {226, 58, 56};
#define DOT(cx, cy, w) do { const float q[2][2] = {{cx, cy}, {(cx) + 0.1f, cy}}; stroke(g, q, 2, (w) * s, line); } while (0)
#define LINE(ax, ay, bx, by, w, c) do { const float q[2][2] = {{ax, ay}, {bx, by}}; stroke(g, q, 2, (w) * s, c); } while (0)
    if (s < 0.1f) return;
    switch ((int)it->p[0]) {
    case MARK_BANG: LINE(x + 6 * s, y - 34 * s, x, y + 6 * s, 14, line); DOT(x - 4 * s, y + 28 * s, 15); break;
    case MARK_ASK: {
        float pt[20][2];
        int n = quad(pt, 0, x - 18 * s, y - 20 * s, x - 6 * s, y - 48 * s, x + 14 * s, y - 28 * s);
        n = quad(pt, n, x + 14 * s, y - 28 * s, x + 24 * s, y - 10 * s, x, y + 6 * s);
        stroke(g, (const float(*)[2])pt, n, 11 * s, line);
        DOT(x - 1, y + 27 * s, 13);
        break;
    }
    case MARK_DOTS: for (int i = -1; i <= 1; i++) DOT(C + i * 32 * s, 74, 14); break;
    case MARK_ANGER: /* 青筋：四个朝外的折角 */
        for (int i = 0; i < 4; i++) {
            float ux = i & 1 ? 1 : -1, uy = i & 2 ? 1 : -1;
            const float q[3][2] = {{x + ux * 7 * s, y + uy * 27 * s}, {x + ux * 8 * s, y + uy * 8 * s}, {x + ux * 27 * s, y + uy * 7 * s}};
            stroke(g, q, 3, 8 * s, red);
        }
        break;
    case MARK_GLOOM: for (int i = 0; i < 5; i++) LINE(C + 44 + i * 24, 46 + i * 9, C + 44 + i * 24, 46 + i * 9 + (i & 1 ? 40 : 58) * s, 7, line); break;
    }
}

/* p: 每个 Z 的 x、y、大小 */
static void draw_zzz(const ctx_t *g, const cat_item_t *it)
{
    for (int i = 0; i < 3; i++) {
        float x = it->p[i * 3], y = it->p[i * 3 + 1], s = it->p[i * 3 + 2];
        if (s < 2) continue;
        float pt[4][2] = {{x - s, y - s}, {x + s, y - s}, {x - s, y + s}, {x + s, y + s}};
        stroke(g, (const float(*)[2])pt, 4, 3 + s * 0.4f, hex(g->l->line));
    }
}

/* p: 0,1 左眼中心 2 右眼x 3 半径 */
static void draw_glasses(const ctx_t *g, const cat_item_t *it)
{
    const float *p = it->p, r = p[3], y0 = p[1], in = (r - 6) * (r - 6), out = (r + 6) * (r + 6), k = 1 / (2 * r);
    const rgb_t c = g->l->line > 0x808080 ? (rgb_t){236, 190, 96} : (rgb_t){52, 40, 44}; /* 深色毛配金边 */
    cat_rect_t b = cut(it->box, g->k);
    EACH_PIXEL(b) {
        float x = xi + 0.5f, y = yi + 0.5f - y0, dx = x - (x < C ? p[0] : p[2]), d = dx * dx + y * y, a = 0;
        if (d >= in && d <= out) { a = (d - r * r) * k; a = cov01(4.5f - (a < 0 ? -a : a) + 0.5f); }
        if (d > r * r && x > p[0] && x < p[2]) a = maxf(a, cov01(4 - fabsf(y + 8) + 0.5f)); /* 鼻梁 */
        put(PX, c, a);
    }
}

/* p: 0 进度 */
static void draw_ring(const ctx_t *g, const cat_item_t *it)
{
    const float R = 225, hw = 6, pr = it->p[0], ang = pr * 6.2831853f, ex = sinf(ang), ey = -cosf(ang);
    const float in2 = (R - hw - 1) * (R - hw - 1), out2 = (R + hw + 1) * (R + hw + 1);
    const rgb_t track = {0, 0, 0}, fill = {143, 224, 58};
    EACH_PIXEL(g->k) {
        float x = xi + 0.5f - C, y = yi + 0.5f - C, d2 = x * x + y * y;
        if (d2 < in2 || d2 > out2) continue;
        float d = (d2 - R * R) * (1 / (2 * R)), a = cov01(hw - (d < 0 ? -d : d) + 0.5f);
        put(PX, track, a * 0.4f);
        if (pr <= 0) continue;
        bool on = pr >= 1 || (pr <= 0.5f ? x >= 0 && x * ey - y * ex <= 0 : x >= 0 || x * ey - y * ex <= 0);
        float c1x = x, c1y = y + R, c2x = x - ex * R, c2y = y - ey * R;
        float cap = maxf(hw * hw - c1x * c1x - c1y * c1y, hw * hw - c2x * c2x - c2y * c2y) * (1 / (2 * hw)) + 0.5f;
        put(PX, fill, on ? a : cov01(cap));
    }
}

enum { IT_BLUSH, IT_WHISKERS, IT_MOUTH, IT_EYE, IT_GLASSES, IT_DROP, IT_ZZZ, IT_MARK, IT_RING };
static void (*const draw[])(const ctx_t *, const cat_item_t *) = {draw_blush, draw_whiskers, draw_mouth, draw_eye, draw_glasses, draw_drop, draw_zzz, draw_mark, draw_ring};

/* ---------- 这一帧有哪些部件 ---------- */
static float q8(float v) { return floorf(v * 8 + 0.5f) / 8; } /* 1/8 像素以内的变化不重画 */
static float q64(float v) { return floorf(v * 64 + 0.5f) / 64; }

static cat_item_t *add(cat_item_t *list, int *n, int kind, cat_rect_t b)
{
    cat_item_t *it = &list[(*n)++];
    memset(it, 0, sizeof *it);
    it->kind = kind, it->box = b;
    return it;
}

static int layout(const cat_t *c, cat_item_t *list)
{
    const cat_pose_t *s = &c->cur;
    int n = 0;
    if (c->away) {
        if (c->ring >= 0) add(list, &n, IT_RING, (cat_rect_t){0, 0, CAT_S, CAT_S})->p[0] = floorf(minf(1, c->ring) * 400) / 400;
        return n;
    }
    float shx = s->tremble * sinf(c->t * 71), shy = s->tremble * 0.6f * sinf(c->t * 57 + 1);
    float breath = sinf(c->t * 1.6f) * 1.5f;
    float gx = clampf(s->gaze_x + c->gx, -1, 1), gy = clampf(s->gaze_y + c->gy, -1, 1);
    float ox = gx * 12 + shx, oy = gy * 9 + shy + breath; /* 五官跟着视线整体挪一点，像在转头 */

    if (s->blush > 0.02f)
        for (int e = -1; e <= 1; e += 2) {
            float x = q8(C + e * 146 + ox * 0.4f);
            cat_item_t *it = add(list, &n, IT_BLUSH, box(x - 28, 337, x + 28, 367));
            it->p[0] = x, it->p[1] = q64(clampf(s->blush, 0, 1));
        }
    int wn = imin(3, c->look.whiskers);
    for (int e = -1; e <= 1 && wn; e += 2) {
        float d = q8(s->whisker + breath);
        cat_item_t *it = add(list, &n, IT_WHISKERS, e < 0 ? box(C - 198, 285, C - 138, 402) : box(C + 138, 285, C + 198, 402));
        it->p[0] = (float)e, it->p[1] = clampf(d, -24, 24), it->p[2] = (float)wn;
    }
    {
        float x = q8(C + ox * 0.8f), y = q8(oy * 0.8f), open = q64(clampf(s->mouth, 0, 1.1f)), w = q64(clampf(1 + s->mouth_w, 0.4f, 1.4f));
        cat_item_t *it = add(list, &n, IT_MOUTH, box(x - 46, NOSE_Y - 10 + y, x + 46, MOUTH_Y + y + maxf(24, 12 + 44 * open)));
        it->p[0] = x, it->p[1] = y, it->p[2] = q64(clampf(s->smile, -1.2f, 0.3f)), it->p[3] = open, it->p[4] = w;
    }
    for (int e = -1; e <= 1; e += 2) {
        float r = q8(clampf(EYE_R * c->look.eye_size / 100.0f * (1 + s->size), 40, 100));
        float x = q8(C + e * EYE_X + ox), y = q8(EYE_Y + oy), wink = fabsf(s->asym) > 0.7f ? maxf(0, e * s->asym) : 0;
        float up = clampf(s->lid_up + maxf(0, e * s->asym), 0, 1), lo = clampf(s->lid_low + wink, 0, 1);
        up = up + (1 - up) * c->blink, lo = lo + (1 - lo) * c->blink;
        cat_item_t *it = add(list, &n, IT_EYE, box(x - r - 2, y - r - 2, x + r + 2, y + r + 2));
        float pr = r * 0.66f * c->look.pupil / 100.0f * (1 + s->pupil);
        it->p[0] = x, it->p[1] = y, it->p[2] = r, it->p[3] = q64(up), it->p[4] = q64(lo), it->p[5] = q8(s->tilt), it->p[6] = q8(s->arc);
        it->p[7] = q8(clampf(pr * (1 - 0.72f * clampf(s->slit, 0, 1)), 6, r * 0.73f)), it->p[8] = q8(clampf(pr * (1 + 0.12f * clampf(s->slit, 0, 1)), 8, r * 0.84f)); /* 瞳孔再大也留一圈虹膜，不和深色毛混在一起 */
        it->p[9] = q8(gx * minf(r * 0.2f, r * EYE_W - it->p[7] - 5)), it->p[10] = q8(gy * minf(r * 0.18f, r - it->p[8] - 5));
        it->p[11] = s->eye, it->p[12] = (float)e, it->p[13] = (int)s->eye == EYE_SPIRAL ? q8(fmodf(c->t * 5, 6.2831853f)) : 0;
    }
    if (c->look.wear == WEAR_GLASSES) {
        float r = 97, x = q8(C - EYE_X + ox * 0.5f), y = q8(EYE_Y + oy * 0.5f);
        cat_item_t *it = add(list, &n, IT_GLASSES, box(x - r - 7, y - r - 7, x + 2 * EYE_X + r + 7, y + r + 7));
        it->p[0] = x, it->p[1] = y, it->p[2] = x + 2 * EYE_X, it->p[3] = r;
    }
    if (s->sweat > 0.05f) {
        float t = fmodf(c->t * 0.5f, 1), x = C + 150, y = q8(92 + 34 * t * t);
        cat_item_t *it = add(list, &n, IT_DROP, box(x - 18, y - 27, x + 18, y + 20));
        it->p[0] = x, it->p[1] = y, it->p[2] = q64(clampf(s->sweat, 0, 1) * minf(1, (1 - t) * 5));
    }
    if (s->tear > 0.05f)
        for (int e = -1; e <= 1; e += 2) { /* 眼泪：两边错开往下滑 */
            float t = fmodf(c->t * 0.45f + (e > 0 ? 0.5f : 0), 1), x = q8(C + e * 122 + ox), y = q8(336 + 54 * t * t);
            cat_item_t *it = add(list, &n, IT_DROP, box(x - 18, y - 27, x + 18, y + 20));
            it->p[0] = x, it->p[1] = y, it->p[2] = q64(clampf(s->tear, 0, 1) * minf(1, minf(t * 6, (1 - t) * 5)));
        }
    if (s->zzz > 0.05f) {
        cat_item_t *it = add(list, &n, IT_ZZZ, box(C - 6, 18, C + 100, 118));
        for (int i = 0; i < 3; i++) {
            float t = fmodf(c->t * 0.28f + i / 3.0f, 1);
            it->p[i * 3] = q8(C + 14 + 62 * t + 5 * sinf(t * 9)), it->p[i * 3 + 1] = q8(100 - 62 * t);
            it->p[i * 3 + 2] = q8(s->zzz * (4 + 10 * t) * minf(1, (1 - t) * 5));
        }
    }
    if ((int)s->mark && c->pop > 0.05f) {
        cat_item_t *it = add(list, &n, IT_MARK, box(C - 52, 16, C + 160, 146));
        it->p[0] = s->mark, it->p[1] = q64(clampf(c->pop, 0, 1.2f));
    }
    if (c->ring >= 0) add(list, &n, IT_RING, (cat_rect_t){0, 0, CAT_S, CAT_S})->p[0] = floorf(minf(1, c->ring) * 400) / 400;
    return n;
}

int cat_render(cat_t *c, uint16_t *fb, cat_rect_t *out)
{
    cat_item_t now[CAT_ITEMS];
    int n = layout(c, now), m = 0;
    cat_rect_t r[CAT_ITEMS * 2];
    if (c->all) r[m++] = (cat_rect_t){0, 0, CAT_S, CAT_S};
    else {
        for (int i = 0; i < n; i++) {
            bool same = false;
            for (int j = 0; j < c->shown_n; j++) same |= !memcmp(&now[i], &c->shown[j], sizeof now[i]);
            if (!same) r[m++] = now[i].box;
        }
        for (int j = 0; j < c->shown_n; j++) {
            bool same = false;
            for (int i = 0; i < n; i++) same |= !memcmp(&now[i], &c->shown[j], sizeof now[i]);
            if (!same) r[m++] = c->shown[j].box;
        }
        for (int i = 0; i < m; i++) /* 相交的合并，直到互不重叠 */
            for (int j = i + 1; j < m; j++)
                if (!empty(cut(r[i], r[j]))) {
                    r[i] = (cat_rect_t){(int16_t)imin(r[i].x0, r[j].x0), (int16_t)imin(r[i].y0, r[j].y0), (int16_t)imax(r[i].x1, r[j].x1), (int16_t)imax(r[i].y1, r[j].y1)};
                    r[j] = r[--m];
                    i = -1;
                    break;
                }
    }
    /* 互不重叠的框来自不同部件，合并后不会超过 CAT_RECTS；万一超过就整屏 */
    if (m > CAT_RECTS) r[0] = (cat_rect_t){0, 0, CAT_S, CAT_S}, m = 1;
    for (int i = 0; i < m; i++) {
        for (int y = r[i].y0; y < r[i].y1; y++)
            memcpy(&fb[y * CAT_S + r[i].x0], &c->bg[y * CAT_S + r[i].x0], (size_t)(r[i].x1 - r[i].x0) * 2);
        ctx_t g = {fb, r[i], &c->look};
        for (int k = 0; k < n; k++)
            if (!empty(cut(now[k].box, r[i]))) {
                ctx_t h = g;
                h.k = cut(now[k].box, r[i]);
                draw[now[k].kind](&h, &now[k]);
            }
        out[i] = r[i];
    }
    memcpy(c->shown, now, sizeof now[0] * (size_t)n);
    c->shown_n = n, c->all = false;
    return m;
}

/* ---------- 动起来 ---------- */
static float rnd(cat_t *c, float a, float b)
{
    c->rng ^= c->rng << 13, c->rng ^= c->rng >> 17, c->rng ^= c->rng << 5;
    return a + (b - a) * (float)(c->rng % 10000) / 10000.0f;
}

void cat_init(cat_t *c, uint16_t *bg, const cat_look_t *look, uint32_t seed)
{
    memset(c, 0, sizeof *c);
    c->bg = bg, c->rng = seed ? seed : 1, c->ring = -1;
    c->blink_in = 2, c->glance_in = 1.5f;
    cat_set_look(c, look);
}

void cat_set_look(cat_t *c, const cat_look_t *look)
{
    c->look = *look;
    c->look.eye_size = (uint8_t)imax(80, imin(115, look->eye_size));
    c->look.pupil = (uint8_t)imax(50, imin(130, look->pupil));
    if (c->look.pattern >= CAT_PATTERNS) c->look.pattern = CAT_PLAIN;
    if (c->look.wear >= WEAR_COUNT) c->look.wear = WEAR_NONE;
    if (c->away == CAT_SCENE_NOTE) paint_note(c);
    else if (c->away) paint_nest(c);
    else paint_bg(c);
    c->all = true;
}

void cat_set_away(cat_t *c, int away)
{
    if (c->away == away) return;
    c->away = (uint8_t)away;
    cat_look_t l = c->look;
    cat_set_look(c, &l);
}

void cat_set_mood(cat_t *c, int mood) { if (mood >= 0 && mood < CAT_MOODS) c->mood = mood; }
void cat_snap(cat_t *c) { c->cur = *cat_mood_pose(c->mood), memset(&c->vel, 0, sizeof c->vel), c->pop = 1; }
void cat_look_at(cat_t *c, float x, float y, float secs) { c->look_x = clampf(x, -1, 1), c->look_y = clampf(y, -1, 1), c->look_s = secs; }
void cat_set_ring(cat_t *c, float p) { c->ring = p < 0 ? -1 : minf(1, p); }

void cat_tick(cat_t *c, float dt)
{
    dt = clampf(dt, 0, 0.1f);
    c->t += dt;
    if (c->t > 3600) c->t -= 3600;
    /* 每个参数都是一根略带回弹的弹簧 */
    const cat_pose_t *goal = cat_mood_pose(c->mood);
    const float *to = (const float *)goal;
    float *v = (float *)&c->vel, *x = (float *)&c->cur;
    for (float left = dt; left > 0; left -= 0.01f) {
        float h = minf(left, 0.01f);
        for (int i = 2; i < CAT_POSE_N; i++) v[i] += ((to[i] - x[i]) * 210 - v[i] * 22) * h, x[i] += v[i] * h;
    }
    /* 换眼睛画法：先眨一下，闭上的瞬间切换 */
    if (c->cur.eye != goal->eye) {
        if (c->blink >= 0.99f) c->cur.eye = goal->eye;
        else if (c->blink_in > 0) c->blink_in = 0;
    }
    if (c->cur.mark != goal->mark) c->cur.mark = goal->mark, c->pop = 0;
    c->pop = minf(1, c->pop + dt * 6);
    /* 眨眼 */
    if ((c->blink_in -= dt) <= 0) {
        float t = -c->blink_in;
        c->blink = t < 0.07f ? t / 0.07f : t < 0.14f ? 1 : maxf(0, 1 - (t - 0.14f) / 0.12f);
        if (t >= 0.26f) c->blink = 0, c->blink_in = rnd(c, 0, 1) < 0.15f ? 0.12f : rnd(c, 2, 6); /* 偶尔连眨两下 */
    }
    /* 没人逗它时自己东张西望 */
    if (c->look_s > 0) c->look_s -= dt;
    else if ((c->glance_in -= dt) <= 0) {
        bool away = rnd(c, 0, 1) < 0.55f;
        c->look_x = away ? rnd(c, -0.6f, 0.6f) : 0, c->look_y = away ? rnd(c, -0.35f, 0.35f) : 0;
        c->glance_in = rnd(c, 0.8f, 3.5f);
    }
    float k = 1 - expf(-dt * 16);
    c->gx += (c->look_x - c->gx) * k, c->gy += (c->look_y - c->gy) * k;
}
