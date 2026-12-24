#include "growth.h"
#include <stdio.h>
#include <string.h>
static int fails, n;
#define OK(x) (n++, (x) ? 0 : (fails++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x)))
#define D0 20444
static checkin_t c;
static growth_t g;
static int got[5], last[5];
static void drain(bool awake)
{
    grow_event_t e;
    int guard = 0;
    while ((e = growth_update(&g, &c, awake)).kind && guard++ < 100) got[e.kind]++, last[e.kind] = e.id;
    OK(guard < 100);
}
static void begin(uint32_t seed) { ck_init(&c, D0), growth_init(&g, D0, seed), memset(got, 0, sizeof got); }
static void train(uint32_t steps) { ck_steps(&c, steps), ck_exercise(&c, CK_SQUAT, 20); }
int main(void)
{
    begin(5); drain(true); OK(!got[GROW_POINTS]);
    train(6000); drain(true); OK(got[GROW_POINTS] == 1 && got[GROW_UNLOCK] == 1 && growth_unlocked(&g, UN_BAND) && !got[GROW_GIFT]);
    drain(true); OK(got[GROW_POINTS] == 1); /* 不重复发 */
    ck_tick(&c, D0 + 1); drain(false); OK(!got[GROW_GIFT]); drain(true); OK(got[GROW_GIFT] == 1); drain(true); OK(got[GROW_GIFT] == 1);
    /* 每天打卡：每一级到来的大致时间 */
    OK(growth_level(&g) == 1 && !growth_feature(&g, FE_DICE) && !growth_feature(&g, -1) && !growth_feature(&g, FE_COUNT));
    begin(5);
    int at[LEVELS + 1] = {0};
    for (int d = 0; d < 90; d++) {
        ck_tick(&c, D0 + d); drain(true); train(8000); drain(true);
        for (int l = 2; l <= LEVELS; l++) {
            if (!at[l] && growth_level(&g) >= l) at[l] = d + 1;
            OK(growth_feature(&g, l - 2) == (at[l] > 0));
        }
        OK(g.total == d + 1 && g.best_streak == d + 1);
        if (d == 2) OK(growth_unlocked(&g, UN_BELL));
        if (d == 6) OK(growth_unlocked(&g, UN_FLOWER) && growth_unlocked(&g, UN_GLASSES) && !growth_unlocked(&g, UN_STICKER));
    }
    OK(at[2] == 2 && at[3] == 5 && at[9] >= 45 && at[9] <= 60);
    for (int l = 3; l <= LEVELS; l++) OK(at[l] - at[l - 1] >= 2 && at[l] - at[l - 1] <= 15); /* 不会等太久 */
    OK(got[GROW_LEVEL] == FE_COUNT && last[GROW_LEVEL] == LEVELS && got[GROW_UNLOCK] == UN_COUNT && got[GROW_GIFT] == 89);
    printf("升级在第");
    for (int l = 2; l <= LEVELS; l++) printf(" %d", at[l]);
    printf(" 天，收集 %d/%d 种\n", growth_kinds(&g), GIFTS);
    /* 漏打卡：不扣分、不收回 */
    uint32_t p = g.points; ck_tick(&c, D0 + 200); drain(true); OK(g.points >= p && g.unlocked == (1 << UN_COUNT) - 1);
    /* 手机补传几天前的运动，照样算，礼物也补上 */
    begin(5); ck_tick(&c, D0 + 5); drain(true); ck_phone(&c, D0 + 3, 9000, 30), ck_phone(&c, D0 + 4, 9000, 30); drain(true);
    OK(got[GROW_POINTS] == 2 && got[GROW_GIFT] == 2 && g.total == 2 && g.best_streak == 2);
    /* 抚摸每天最多 3 分 */
    begin(5); for (int i = 0; i < 9; i++) growth_stroke(&g, D0); OK(g.points == 3); growth_stroke(&g, D0 + 1); OK(g.points == 4);
    begin(5); OK(growth_play(&g, D0) && !growth_play(&g, D0) && g.points == 3 && growth_play(&g, D0 + 1) && g.points == 6);
    /* 走得多，好东西多 */
    int good[2] = {0};
    for (int k = 0; k < 2; k++)
        for (uint32_t s = 1; s <= 2000; s++) {
            begin(s * 7919); train(k ? 12000 : 6000); ck_tick(&c, D0 + 1); drain(true);
            good[k] += gift_list[last[GROW_GIFT]].tier > 0;
        }
    OK(good[0] > 360 && good[0] < 560 && good[1] > 1080 && good[1] < 1320);
    OK(!growth_unlocked(&g, -1) && !growth_unlocked(&g, 99) && !growth_have(&g, 99));
    printf("%d checks, %d failed, state %zu bytes\n", n, fails, sizeof g);
    return fails != 0;
}
