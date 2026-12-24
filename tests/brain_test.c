#include "brain.h"
#include "cat_face.h"
#include <stdio.h>
#include <string.h>
static int fails, n;
#define OK(x) (n++, (x) ? 0 : (fails++, printf("FAIL %s:%d %s (第 %d 天 %02d:%02d)\n", __FILE__, __LINE__, #x, (int)(b.now / 86400 - D0), (int)(b.now / 3600 % 24), (int)(b.now / 60 % 60))))
#define D0 20444 /* 周一 */
#define T(d, h, m) (((int64_t)D0 + (d)) * 86400 + (h) * 3600 + (m) * 60)
static brain_t b;
static checkin_t c;
static brain_out_t o;
static int said[SAY_COUNT];
static bool loud_at_night;
static void begin(int h) { ck_init(&c, D0), brain_init(&b, T(0, h, 0), 7), memset(said, 0, sizeof said); }
static void go(int64_t t) /* 一分钟一分钟地过，记下所有动静 */
{
    while (b.now < t) {
        brain_update(&b, &c, b.now + 60 < t ? b.now + 60 : t);
        brain_say_t s = brain_say(&b);
        said[s]++;
        int h = (int)(b.now / 3600 % 24);
        if (s && s != SAY_LEFT && (h >= 23 || h < 8)) loud_at_night = true;
        brain_get(&b, &c, &o);
        OK(o.mood >= 0 && o.mood < CAT_MOODS);
    }
}
static void train(void) { brain_steps(&b, &c, 6000), brain_exercise(&b, &c, CK_JACK, 30); }
#define CLEAR() memset(said, 0, sizeof said)
int main(void)
{
    /* 完全不动的主人：第 1 天不算，之后没精神、赌气、出走；运动一次找回来 */
    begin(9);
    go(T(1, 12, 1)); OK(ck_stage(&c) == CK_FINE);
    go(T(2, 12, 1)); OK(ck_stage(&c) == CK_LISTLESS && !o.away);
    go(T(3, 12, 1)); OK(ck_stage(&c) == CK_SULKING && !o.away);
    OK(said[SAY_NAG1] && said[SAY_NAG2] && said[SAY_NAG3]);
    CLEAR(); go(T(4, 12, 0)); OK(o.away && o.why == WHY_AWAY && said[SAY_LEFT] == 1);
    CLEAR(); go(T(6, 18, 0)); OK(o.away);
    for (int i = 1; i < SAY_COUNT; i++) OK(!said[i]); /* 不在家就没有任何声音 */
    brain_stroke(&b), brain_poke(&b); OK(brain_say(&b) == SAY_NONE);
    brain_steps(&b, &c, 6000); go(T(6, 18, 2)); OK(o.away && o.ring >= .5f && o.ring < 1); /* 只走路还不够 */
    brain_exercise(&b, &c, CK_JACK, 30); go(T(6, 18, 3)); OK(!o.away && said[SAY_BACK] == 1 && !said[SAY_CHEER] && o.mood == CAT_LOVE);
    CLEAR(); go(T(6, 22, 59)); OK(!said[SAY_NAG1] && !said[SAY_NAG2]); /* 已达标，不再催 */
    OK(!loud_at_night);

    /* 勤快的主人两周：每天庆祝一次，变活泼，记住 18 点，提前等 */
    begin(9);
    for (int d = 0; d < 14; d++) {
        go(T(d, 18, 10)); train(); go(T(d, 23, 30));
        OK(said[SAY_CHEER] == d + 1 && !o.away && o.mood == CAT_ASLEEP);
    }
    OK(brain_usual_hour(&b) == 18 && brain_trait(&b) == TRAIT_LIVELY && ck_streak(&c) == 14);
    CLEAR(); go(T(14, 17, 30)); OK(said[SAY_WAIT] == 1 && o.mood == CAT_AMAZED && o.suggest == CK_JACK); OK(said[SAY_MORNING] == 1);
    OK(!loud_at_night);

    /* 久坐：1 小时后叫，三遍为止；走动后重新计时 */
    begin(9); go(T(0, 9, 59)); OK(!said[SAY_NAG1]);
    go(T(0, 10, 1)); OK(said[SAY_NAG1] == 1 && !said[SAY_NAG2]);
    go(T(0, 15, 0)); OK(said[SAY_NAG1] == 1 && said[SAY_NAG2] == 1 && said[SAY_NAG3] == 1);
    brain_steps(&b, &c, 100); CLEAR(); go(T(0, 15, 50)); OK(!said[SAY_NAG1]); go(T(0, 16, 5)); OK(said[SAY_NAG1] == 1);
    /* 一直在走动就不催；到了傍晚没达标才催；摸摸它能换半小时清静 */
    begin(9);
    for (int m = 0; m < 600; m += 20) brain_steps(&b, &c, 5), go(T(0, 9, m));
    OK(!said[SAY_NAG1]);
    go(T(0, 19, 1)); OK(said[SAY_NAG1] == 1); brain_stroke(&b); brain_say(&b); CLEAR(); go(T(0, 19, 29)); OK(!said[SAY_NAG1] && !said[SAY_NAG2]);
    go(T(0, 19, 32)); OK(said[SAY_NAG1] == 1);
    begin(18); go(T(0, 23, 30)); OK(said[SAY_NAG1] == 1 && said[SAY_NAG2] == 1 && said[SAY_NAG3] == 1); /* 一晚最多三遍 */
    /* 休息日不催 */
    begin(9); OK(ck_rest(&c)); go(T(0, 22, 59)); OK(!said[SAY_NAG1]);

    /* 夜里：睡觉；被摸醒会不高兴，过几分钟又睡；半夜达标不出声 */
    begin(22); go(T(0, 23, 5)); OK(o.mood == CAT_ASLEEP);
    brain_stroke(&b); brain_get(&b, &c, &o); OK(o.mood == CAT_ANNOYED); go(T(0, 23, 12)); OK(o.mood == CAT_ASLEEP);
    CLEAR(); train(); go(T(0, 23, 30)); OK(!said[SAY_CHEER] && ck_is_done(&c, D0));

    /* 戳：先疼，再生气 */
    begin(10); brain_poke(&b); brain_get(&b, &c, &o); OK(o.mood == CAT_OUCH);
    for (int i = 0; i < 12; i++) brain_poke(&b);
    brain_get(&b, &c, &o); OK(o.mood == CAT_RAGE && brain_say(&b) == SAY_GROWL);
    /* 陪玩：更开心；睡着时被弄醒会不高兴；不在家没反应 */
    begin(10); b.fun = b.love = .2f; brain_play(&b); OK(b.fun > .27f && b.love > .23f && b.strokes == 1);
    begin(22); go(T(0, 23, 5)); brain_play(&b); brain_get(&b, &c, &o); OK(o.mood == CAT_ANNOYED);
    b.away = true, b.fun = 0; brain_play(&b); OK(b.fun == 0);
    /* 运动模式：显示进度圈；忘了结束会自己停 */
    begin(10); brain_workout(&b, CK_SQUAT); brain_get(&b, &c, &o); OK(o.mood == CAT_WORKOUT && o.ring >= 0);
    go(T(0, 10, 7)); OK(o.why != WHY_WORKOUT);

    /* 性格：常摸变黏人，常戳变傲娇 */
    begin(9); for (int d = 0; d < 6; d++) { go(T(d, 10, 0)); for (int i = 0; i < 8; i++) brain_stroke(&b); } go(T(6, 9, 0)); OK(brain_trait(&b) == TRAIT_CLINGY);
    begin(9); for (int d = 0; d < 3; d++) { go(T(d, 10, 0)); for (int i = 0; i < 8; i++) brain_poke(&b); } go(T(3, 0, 1)); OK(brain_trait(&b) == TRAIT_SASSY);

    /* 关机几天再开：状态对得上，不会一开机就乱叫；手机补传能把它叫回来 */
    begin(9); CLEAR(); b.love = 0.1f; go(T(0, 10, 30)); OK(said[SAY_MISS] == 1); go(T(0, 12, 59)); OK(said[SAY_MISS] == 2); /* 想你：隔两小时才再叫 */
    CLEAR(); go(T(0, 23, 0)); CLEAR(); go(T(1, 7, 59)); OK(!said[SAY_MISS]); /* 夜里不叫 */
    begin(9); brain_update(&b, &c, T(3, 20, 0)); OK(brain_say(&b) == SAY_NONE && ck_stage(&c) == CK_SULKING);
    begin(9); brain_update(&b, &c, T(5, 12, 0)); brain_get(&b, &c, &o); OK(o.away && brain_say(&b) == SAY_LEFT);
    ck_phone(&c, D0 + 4, 8000, 30); go(T(5, 12, 1)); OK(!o.away && said[SAY_BACK] == 1);
    begin(9); brain_update(&b, &c, T(900, 9, 0)); OK(ck_stage(&c) == CK_RUNAWAY && c.today == D0 + 900);
    int64_t t = b.now; brain_update(&b, &c, t - 9999); OK(b.now == t); /* 时间倒退 */
    printf("%d checks, %d failed, state %zu bytes\n", n, fails, sizeof b);
    return fails != 0;
}
