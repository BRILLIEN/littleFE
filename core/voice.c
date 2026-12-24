#include "voice.h"
#include "brain.h"
#include <math.h>
#include <string.h>

#define PI2 6.2831853f
#define BLOCK 64 /* 每隔这么多采样重算一次谐波大小 */

/* 关键点：时间（秒）、音高（Hz）、音量、共鸣峰 1、共鸣峰 2（Hz）、气声 0..1 */
typedef struct { float t, f, a, f1, f2, h; } key_t_;
typedef struct { const key_t_ *k; uint8_t n; float trill, rough; } part_t; /* trill: 弹舌的程度；rough: 嘶哑的程度 */
#define P(arr, tr, ro) {arr, sizeof arr / sizeof *arr, tr, ro}

/* m-i-a-o-u：闭嘴（共鸣低）→ 张开 → 收圆 */
static const key_t_ k_chirp[] = {{0, 430, 0, 420, 1300, .1f}, {.04f, 450, .6f, 480, 1500, .1f}, {.17f, 520, .7f, 620, 1900, .05f}, {.27f, 760, .8f, 900, 2300, .04f}, {.36f, 900, 0, 800, 2400, .05f}};
static const key_t_ k_soft[] = {{0, 560, 0, 420, 1500, .1f}, {.07f, 600, .35f, 480, 2500, .08f}, {.2f, 700, .62f, 950, 2300, .06f}, {.36f, 650, .42f, 800, 1500, .06f}, {.5f, 560, 0, 480, 1000, .1f}};
static const key_t_ k_meow[] = {{0, 520, 0, 400, 1500, .1f}, {.07f, 570, .45f, 460, 2700, .06f}, {.2f, 760, .95f, 1050, 2500, .04f}, {.38f, 740, .9f, 1200, 2000, .04f}, {.56f, 620, .5f, 800, 1300, .06f}, {.74f, 500, 0, 450, 900, .1f}};
static const key_t_ k_call1[] = {{0, 560, 0, 420, 1600, .1f}, {.06f, 640, .7f, 520, 2800, .06f}, {.18f, 880, 1, 1200, 2600, .05f}, {.42f, 900, 1, 1350, 2200, .06f}, {.6f, 740, .6f, 900, 1500, .06f}, {.72f, 620, 0, 520, 1000, .1f}};
static const key_t_ k_call2[] = {{0, 600, 0, 420, 1600, .1f}, {.07f, 700, .8f, 520, 2800, .06f}, {.24f, 960, 1, 1300, 2600, .06f}, {.62f, 930, 1, 1400, 2200, .08f}, {.9f, 700, .6f, 900, 1400, .08f}, {1.08f, 540, 0, 500, 950, .1f}};
static const key_t_ k_long[] = {{0, 600, 0, 420, 1500, .12f}, {.1f, 680, .4f, 480, 2600, .08f}, {.3f, 780, .7f, 900, 2300, .07f}, {.6f, 700, .7f, 950, 1700, .08f}, {.95f, 540, .5f, 700, 1150, .1f}, {1.3f, 430, 0, 430, 850, .14f}};
static const key_t_ k_ouch[] = {{0, 800, 0, 700, 2300, .1f}, {.02f, 980, 1, 1100, 2700, .1f}, {.09f, 1180, 1, 1450, 2700, .08f}, {.2f, 860, .5f, 1000, 2000, .08f}, {.28f, 640, 0, 700, 1500, .1f}};
static const key_t_ k_growl[] = {{0, 150, 0, 420, 1100, .25f}, {.15f, 165, .8f, 520, 1200, .22f}, {.6f, 190, 1, 650, 1350, .25f}, {1.0f, 175, .9f, 560, 1200, .25f}, {1.35f, 140, 0, 420, 1000, .3f}};
static const key_t_ k_yawn[] = {{0, 420, 0, 600, 1700, .6f}, {.3f, 560, .3f, 1000, 2100, .55f}, {.65f, 620, .5f, 1150, 1900, .35f}, {1.0f, 460, .3f, 800, 1300, .35f}, {1.35f, 330, 0, 480, 900, .5f}};
static const key_t_ k_tick[] = {{0, 700, 0, 900, 2600, .5f}, {.012f, 820, .75f, 1100, 2900, .35f}, {.045f, 700, .3f, 900, 2500, .3f}, {.065f, 600, 0, 800, 2300, .4f}, {.11f, 600, 0, 800, 2300, .4f}};

static const part_t p_chirp[] = {P(k_chirp, .75f, 0)}, p_soft[] = {P(k_soft, 0, 0)}, p_meow[] = {P(k_meow, 0, 0)},
                    p_call[] = {P(k_call1, 0, .08f), P(k_call2, 0, .15f)}, p_long[] = {P(k_long, 0, 0)},
                    p_cheer[] = {P(k_chirp, .75f, 0), P(k_chirp, .6f, 0), P(k_meow, 0, 0)}, p_ouch[] = {P(k_ouch, 0, .1f)},
                    p_growl[] = {P(k_growl, 0, .75f)}, p_yawn[] = {P(k_yawn, 0, 0)},
                    p_chatter[] = {P(k_tick, 0, .2f), P(k_tick, 0, .2f), P(k_tick, 0, .2f), P(k_tick, 0, .2f), P(k_tick, 0, .2f), P(k_soft, .3f, .2f)};
#define S(p, g) {p, sizeof p / sizeof *p, g}
static const struct { const part_t *p; uint8_t n; float gain; } sounds[SND_COUNT] = {
    [SND_CHIRP] = S(p_chirp, .62f), [SND_SOFT] = S(p_soft, .55f), [SND_MEOW] = S(p_meow, .8f), [SND_CALL] = S(p_call, 1), [SND_LONG] = S(p_long, .75f), [SND_CHEER] = S(p_cheer, .85f),
    [SND_OUCH] = S(p_ouch, .85f), [SND_GROWL] = S(p_growl, .8f), [SND_YAWN] = S(p_yawn, .7f), [SND_CHATTER] = S(p_chatter, .6f)};
/* 音色：音高、嘴型大小的倍数、多出来的气声 */
static const struct { float f, mouth, air; } timbres[TIMBRES] = {{1.22f, 1.16f, .05f}, {1, 1, 0}, {.72f, .84f, .02f}};

static float rnd(voice_t *v) /* -1..1 */
{
    v->rng ^= v->rng << 13, v->rng ^= v->rng >> 17, v->rng ^= v->rng << 5;
    return (float)(v->rng >> 8) / 8388608.0f - 1;
}

void voice_init(voice_t *v, uint32_t seed)
{
    memset(v, 0, sizeof *v);
    v->rng = seed ? seed : 1, v->volume = 70, v->duck = 1;
}

static void start_part(voice_t *v)
{
    const part_t *p = &sounds[v->kind].p[v->part];
    v->pos = 0, v->len = (int32_t)(p->k[p->n - 1].t * v->speed * VOICE_RATE), v->phase = v->trill = 0;
    memset(v->amp, 0, sizeof v->amp);
    memset(v->step, 0, sizeof v->step);
}

void voice_play(voice_t *v, snd_t s, bool quiet)
{
    if (s == SND_PURR) { voice_purr(v, 4, quiet); return; }
    if (s <= SND_NONE || s >= SND_COUNT || !v->volume) return;
    v->kind = (uint8_t)s, v->part = 0;
    v->pitch = 1 + .05f * rnd(v), v->speed = 1 + .1f * rnd(v), v->gain = sounds[s].gain * (quiet ? .3f : 1);
    v->duck = 0; /* 几毫秒淡入，打断上一声时不爆音 */
    start_part(v);
}

void voice_purr(voice_t *v, float secs, bool quiet)
{
    if (!v->volume) return;
    int32_t n = (int32_t)(secs * VOICE_RATE);
    if (v->left < n) v->left = n;
    v->r4 = quiet ? .4f : 1;
}

void voice_stop(voice_t *v) { v->kind = SND_NONE, v->left = 0, v->purr = 0, v->level = 0; }
bool voice_busy(const voice_t *v) { return v->kind || v->left > 0 || v->purr > .001f; }
float voice_level(const voice_t *v) { return v->kind ? v->level : 0; }

static key_t_ at(const part_t *p, float t)
{
    int i = 1;
    while (i < p->n - 1 && t > p->k[i].t) i++;
    const key_t_ *a = &p->k[i - 1], *b = &p->k[i];
    float u = (t - a->t) / (b->t - a->t);
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    float s = u * u * (3 - 2 * u);
#define MIX(m, w) (a->m + (b->m - a->m) * (w))
    return (key_t_){t, MIX(f, s), MIX(a, s), MIX(f1, s), MIX(f2, s), MIX(h, u)};
}

static float peak(float f, float c, float w) { float d = (f - c) / w; return 1 / (1 + d * d); }

/* 一小段喵叫，加到 out 上 */
static void meow(voice_t *v, float *out, int n)
{
    const part_t *p = &sounds[v->kind].p[v->part];
    __typeof__(timbres[0]) *tb = &timbres[v->timbre % TIMBRES];
    float t = (float)v->pos / VOICE_RATE / v->speed;
    key_t_ k = at(p, t);
    float f0 = k.f * v->pitch * tb->f * (1 + .012f * sinf(PI2 * 6.5f * t) + .006f * rnd(v)), f1 = k.f1 * tb->mouth, f2 = k.f2 * tb->mouth;
    int nh = (int)(7200 / f0);
    if (nh > 24) nh = 24;
    float sum = 0, want[24] = {0};
    for (int i = 0; i < nh; i++) { /* 谐波按嘴型调大小；最低的那条留一点底 */
        float f = f0 * (float)(i + 1);
        want[i] = (peak(f, f1, 170 + f1 * .16f) + .55f * peak(f, f2, 220 + f2 * .1f) + .1f * peak(f, 4300 * tb->mouth, 600) + (i ? .02f : .12f)) / sqrtf((float)(i + 1));
        sum += want[i] * want[i];
    }
    float g = k.a * .5f / sqrtf(sum + 1e-6f);
    for (int i = 0; i < 24; i++) v->step[i] = (want[i] * g - v->amp[i]) / (float)n;
    float w = f0 / VOICE_RATE, air = k.a * (k.h + tb->air), q = 2 * sinf(3.14159f * (f2 > 3000 ? 3000 : f2) / VOICE_RATE), peak_amp = 0;
    for (int j = 0; j < n; j++) {
        v->phase += w;
        if (v->phase >= 1) v->phase -= 1;
        float s = 0, x = v->phase;
        for (int i = 0; i < nh; i++) v->amp[i] += v->step[i], s += v->amp[i] * sinf(PI2 * x * (float)(i + 1));
        for (int i = nh; i < 24; i++) v->amp[i] = 0;
        v->bp1 += q * v->bp2, v->bp2 += q * (rnd(v) - v->bp1 - .5f * v->bp2); /* 气声：过一遍嘴型 */
        s += air * .35f * v->bp2;
        if (p->trill > 0 || p->rough > 0) {
            v->trill += (p->rough > .5f ? 31.f : p->trill > 0 ? 27.f : 70.f) / VOICE_RATE;
            if (v->trill >= 1) v->trill -= 1;
            float m = .5f - .5f * cosf(PI2 * v->trill), fade = p->trill > 0 ? fmaxf(0, 1 - t / .24f) * p->trill : p->rough;
            s *= 1 - fade * m;
        }
        v->duck += (1 - v->duck) * .012f;
        s *= v->gain * v->duck;
        if (fabsf(s) > peak_amp) peak_amp = fabsf(s);
        out[j] += s;
    }
    v->level += ((k.a > .05f ? fminf(1, k.a * (.35f + k.f1 / 1500)) : 0) - v->level) * .35f;
    v->pos += n;
    if (v->pos >= v->len) {
        if (++v->part < sounds[v->kind].n) start_part(v);
        else v->kind = SND_NONE, v->level = 0;
    }
}

/* 呼噜：每秒二十几下的小鼓点，呼气比吸气响。小喇叭放不出低音，所以能量放在 300-900 Hz */
static void purr(voice_t *v, float *out, int n)
{
    float deep = timbres[v->timbre % TIMBRES].f, target = v->left > 0 ? v->r4 : 0;
    for (int j = 0; j < n; j++) {
        if (v->left > 0) v->left--;
        v->purr += (target - v->purr) * (target > v->purr ? .0002f : .0004f);
        v->purr_pos += 1.f / VOICE_RATE;
        if (v->purr_pos > 2.3f) v->purr_pos -= 2.3f;
        bool in = v->purr_pos > 1.25f;
        float u = in ? (v->purr_pos - 1.25f) / 1.05f : v->purr_pos / 1.25f, breath = sinf(3.14159f * u);
        v->purr_env *= .9945f;
        v->lp += (in ? 27.f : 23.5f) * (.9f + .1f * deep) / VOICE_RATE;
        if (v->lp >= 1) v->lp -= 1 + .06f * rnd(v), v->purr_env = 1 + .2f * rnd(v);
        float x = rnd(v) * v->purr_env, fa = 2 * sinf(3.14159f * (in ? 520 : 400) * (.7f + .3f * deep) / VOICE_RATE), fb = .3f;
        v->r1 += fa * v->r2, v->r2 += fa * (x - v->r1 - .55f * v->r2);
        v->r3 += fb * (v->r2 - v->r3);
        out[j] += v->r3 * v->purr * (.25f + .75f * breath) * (in ? .85f : 1.25f);
    }
}

void voice_render(voice_t *v, int16_t *out, int n)
{
    float g = (float)v->volume / 100, buf[BLOCK];
    g *= g; /* 听起来均匀的音量 */
    while (n > 0) {
        int m = n < BLOCK ? n : BLOCK;
        memset(buf, 0, sizeof buf);
        if (v->kind) meow(v, buf, m);
        if (v->left > 0 || v->purr > .001f) purr(v, buf, m);
        for (int i = 0; i < m; i++) {
            float x = buf[i] * g * 1.5f;
            x = x / (1 + .35f * fabsf(x)); /* 太响时变软，不破音 */
            out[i] = (int16_t)(32000 * (x > 1 ? 1 : x < -1 ? -1 : x));
        }
        out += m, n -= m;
    }
}

snd_t voice_for(int say)
{
    static const uint8_t map[SAY_COUNT] = {[SAY_NAG1] = SND_SOFT, [SAY_NAG2] = SND_MEOW, [SAY_NAG3] = SND_CALL, [SAY_CHEER] = SND_CHEER, [SAY_BACK] = SND_LONG,
                                           [SAY_MORNING] = SND_YAWN, [SAY_WAIT] = SND_CHIRP, [SAY_PURR] = SND_PURR, [SAY_OUCH] = SND_OUCH, [SAY_GROWL] = SND_GROWL, [SAY_MISS] = SND_LONG};
    return say > 0 && say < SAY_COUNT ? (snd_t)map[say] : SND_NONE;
}
