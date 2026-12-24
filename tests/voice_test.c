/* 声音：不爆音、不破音、会停、安静时真的安静。带参数 wav 目录 时把每种声音存成文件，用来试听 */
#include "voice.h"
#include "brain.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int checks, failed;
#define ok(x, ...) do { checks++; if (!(x)) failed++, printf("FAIL %d %s ", __LINE__, #x), printf(__VA_ARGS__), puts(""); } while (0)
static int16_t b[VOICE_RATE * 12];
static const char *name[SND_COUNT] = {"", "chirp", "soft", "meow", "call", "long", "cheer", "ouch", "growl", "yawn", "chatter", "purr"};

static int run(voice_t *v, int chunk) /* 叫到停，返回采样数 */
{
    int n = 0;
    while (voice_busy(v) && n + chunk <= (int)(sizeof b / sizeof *b)) voice_render(v, b + n, chunk), n += chunk;
    return n;
}
static float rms(int n) { double s = 0; for (int i = 0; i < n; i++) s += (double)b[i] * b[i]; return (float)sqrt(s / (n ? n : 1)); }

static void wav(const char *dir, const char *nm, int n)
{
    char p[300]; snprintf(p, sizeof p, "%s/%s.wav", dir, nm);
    FILE *f = fopen(p, "wb"); if (!f) return;
    uint32_t h[11] = {0x46464952, 36 + 2u * (uint32_t)n, 0x45564157, 0x20746d66, 16, 0x00010001, VOICE_RATE, VOICE_RATE * 2, 0x00100002, 0x61746164, 2u * (uint32_t)n};
    fwrite(h, 4, 11, f), fwrite(b, 2, (size_t)n, f), fclose(f);
}

int main(int argc, char **argv)
{
    voice_t v;
    for (int tb = 0; tb < TIMBRES; tb++)
        for (int s = 1; s < SND_COUNT; s++)
            for (uint32_t seed = 1; seed <= (argc > 1 ? 1u : 12u); seed++) {
                voice_init(&v, seed * 7919), v.timbre = (uint8_t)tb;
                voice_play(&v, (snd_t)s, false); ok(voice_busy(&v), "%s", name[s]);
                int n = run(&v, 160); float sec = (float)n / VOICE_RATE, r = rms(n);
                ok(!voice_busy(&v) && sec > .2f && sec < 8, "%s 时长 %.2f", name[s], sec);
                ok(r > 500 && r < 13000, "%s 响度 %.0f", name[s], r);
                int top = 0, jump = 0; for (int i = 1; i < n; i++) { if (abs(b[i]) > top) top = abs(b[i]); if (abs(b[i] - b[i - 1]) > jump) jump = abs(b[i] - b[i - 1]); }
                ok(top > 2500 && top < 32000, "%s 峰值 %d", name[s], top); ok(abs(b[0]) < 300 && abs(b[n - 1]) < 300, "%s 头尾 %d %d", name[s], b[0], b[n - 1]);
                if (argc > 1) { char nm[40]; snprintf(nm, sizeof nm, "%d-%s", tb, name[s]); wav(argv[1], nm, n); if (!tb || tb == 1) printf("%d-%-8s %.2fs rms %5.0f peak %5d jump %5d\n", tb, name[s], sec, r, top, jump); }
                /* 夜里小声 */
                voice_init(&v, seed * 7919), v.timbre = (uint8_t)tb, voice_play(&v, (snd_t)s, true); ok(rms(run(&v, 160)) < r * .5f, "%s 夜里", name[s]);
            }
    /* 静音就是没有声音；停下后全是零 */
    voice_init(&v, 3), v.volume = 0, voice_play(&v, SND_CALL, false), voice_purr(&v, 2, false); ok(!voice_busy(&v), "静音");
    v.volume = 70, voice_play(&v, SND_CALL, false), voice_render(&v, b, 4000), voice_stop(&v), voice_render(&v, b, 4000); ok(rms(4000) == 0 && voice_level(&v) == 0, "停");
    /* 切块大小不影响长短；叫的时候张嘴，呼噜不张嘴 */
    voice_play(&v, SND_MEOW, false); float top = 0; while (voice_busy(&v)) { voice_render(&v, b, 37); float l = voice_level(&v); ok(l >= 0 && l <= 1, "%f", l); if (l > top) top = l; } ok(top > .5f, "张嘴 %f", top);
    voice_purr(&v, 1, false); for (int i = 0; i < 30; i++) { voice_render(&v, b, 512); ok(voice_level(&v) == 0, "呼噜"); }
    /* 一直摸就一直呼噜，停手几秒后停；呼噜时也能叫 */
    for (int i = 0; i < 100; i++) { voice_purr(&v, 3, false); voice_render(&v, b, 1600); }
    ok(v.left <= 3 * VOICE_RATE, "不累加");
    voice_play(&v, SND_CHIRP, false); voice_render(&v, b, 1600); ok(v.kind == SND_CHIRP && v.left > 0, "叠着"); int n = run(&v, 160); ok(n < 6 * VOICE_RATE, "会停 %d", n);
    /* 连着乱叫也不破 */
    for (int i = 0; i < 3000; i++) { voice_play(&v, (snd_t)(i * 7 % (SND_COUNT + 2) - 1), i % 3 == 0); v.timbre = (uint8_t)(i % 5); voice_render(&v, b, 200 + i % 300); for (int j = 0; j < 200; j++) ok(b[j] > -32001 && b[j] < 32001, "乱叫"); }
    for (int i = -1; i <= SAY_COUNT; i++) ok((voice_for(i) != SND_NONE) == (i > 0 && i < SAY_COUNT && i != SAY_LEFT), "动静 %d", i);
    printf("%d checks, %d failed, state %zu bytes\n", checks, failed, sizeof v);
    return failed != 0;
}
