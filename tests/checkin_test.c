#include "checkin.h"
#include <stdio.h>
#include <string.h>
static int fails, n;
#define OK(x) (n++, (x) ? 0 : (fails++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x)))
#define MON 20444 /* 2025-12-22，周一 */
static checkin_t c;
static bool finish(void) { ck_steps(&c, 6000); return ck_exercise(&c, CK_SQUAT, 20); }
int main(void)
{
    ck_init(&c, MON);
    OK(ck_stage(&c) == CK_FINE && ck_progress(&c) == 0);
    OK(!ck_steps(&c, 5999)); OK(!ck_exercise(&c, CK_SQUAT, 20)); /* 只差一步 */
    OK(!ck_is_done(&c, MON) && ck_progress(&c) < 1);
    OK(ck_steps(&c, 1)); OK(!ck_steps(&c, 1)); /* 只庆祝一次 */
    OK(ck_progress(&c) == 1 && ck_streak(&c) == 1);
    c.goal_steps = 9000; OK(ck_is_done(&c, MON)); c.goal_steps = 6000;

    ck_init(&c, MON); ck_steps(&c, 20000); OK(!ck_is_done(&c, MON)); /* 只走路不够 */
    OK(!ck_exercise(&c, CK_JACK, 15)); OK(!ck_exercise(&c, CK_SQUAT, 10)); /* 两个半项不能拼成一项 */
    OK(!ck_exercise(&c, 99, 50) && !ck_exercise(&c, -1, 50));

    /* 领养日没完成不算漏；之后 1、2、3 天逐级变化，完成一次就回来 */
    ck_init(&c, MON);
    ck_tick(&c, MON + 1); OK(ck_stage(&c) == CK_FINE);
    ck_tick(&c, MON + 2); OK(ck_stage(&c) == CK_LISTLESS);
    ck_tick(&c, MON + 3); OK(ck_stage(&c) == CK_SULKING);
    ck_tick(&c, MON + 4); OK(ck_stage(&c) == CK_RUNAWAY);
    ck_tick(&c, MON + 30); OK(ck_stage(&c) == CK_RUNAWAY && ck_misses(&c) == 29);
    OK(finish() && ck_stage(&c) == CK_FINE && ck_streak(&c) == 1);
    ck_tick(&c, MON + 31); OK(ck_stage(&c) == CK_FINE);

    /* 休息卡：每周一张，不断连续记录，也不抵消之前漏的 */
    ck_init(&c, MON); finish();
    ck_tick(&c, MON + 1); OK(ck_rest(&c)); OK(!ck_rest(&c));
    ck_tick(&c, MON + 2); OK(ck_stage(&c) == CK_FINE && ck_streak(&c) == 1);
    OK(finish() && ck_streak(&c) == 2); OK(!ck_rest(&c));
    ck_tick(&c, MON + 6); OK(!ck_rest(&c)); /* 周日，仍是同一周 */
    ck_tick(&c, MON + 7); OK(ck_rest(&c));  /* 新的一周 */
    ck_tick(&c, MON + 8); OK(ck_misses(&c) == 4);

    /* 手机数据：取大不相加；重复传不累加；补传能把猫找回来；太旧或未来的不收 */
    ck_init(&c, MON); ck_steps(&c, 4000); ck_phone(&c, MON, 5000, 0); ck_phone(&c, MON, 5000, 0);
    OK(ck_day_steps(&c, MON) == 5000);
    ck_tick(&c, MON + 4); OK(ck_stage(&c) == CK_RUNAWAY);
    OK(ck_phone(&c, MON + 3, 7000, 30)); OK(ck_stage(&c) == CK_FINE);
    OK(!ck_phone(&c, MON + 5, 9000, 60) && !ck_phone(&c, MON - 1, 9000, 60));
    ck_tick(&c, MON + 20); OK(!ck_phone(&c, MON + 12, 9000, 60)); OK(ck_phone(&c, MON + 13, 9000, 60));

    /* 日期倒退（跨时区）不清数据；关机很久、环形缓冲绕回都正常 */
    ck_init(&c, MON); ck_tick(&c, MON + 1); finish(); ck_tick(&c, MON); OK(c.today == MON + 1 && ck_is_done(&c, MON + 1));
    ck_tick(&c, MON + 5000); OK(ck_stage(&c) == CK_RUNAWAY && ck_streak(&c) == 0 && ck_progress(&c) == 0);
    ck_init(&c, MON);
    for (int i = 0; i < 1000; i++) { ck_tick(&c, MON + i); OK(ck_progress(&c) == 0); finish(); }
    OK(ck_streak(&c) == CK_HISTORY && ck_misses(&c) == 0);
    ck_init(&c, MON); for (int i = 0; i < 3; i++) ck_exercise(&c, CK_PLANK, 40000); OK(c.detail[MON % CK_DETAIL].ex[CK_PLANK] == 65535);
    printf("%d checks, %d failed, state %zu bytes\n", n, fails, sizeof c);
    return fails != 0;
}
