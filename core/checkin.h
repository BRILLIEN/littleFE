/* 每日运动打卡。纯 C，不依赖 LVGL 和硬件：固件、模拟器共用；整个状态是一个可直接存盘的结构体。
   "天" = 本地日期的天数编号。时间未校准时不要调用 ck_tick，否则会误判漏打卡。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define CK_VERSION 1
#define CK_HISTORY 400 /* 打卡日历保留的天数 */
#define CK_DETAIL 8    /* 保留明细的天数：手机可以补传最近一周的数据 */

enum { CK_SQUAT, CK_JACK, CK_ROPE, CK_STRETCH, CK_PLANK, CK_EX_COUNT }; /* 前三项计次数，后两项计秒 */
enum { CK_F_DONE = 1, CK_F_REST = 2 };

typedef struct {
    uint32_t board_steps, phone_steps;
    uint16_t phone_workout_min;
    uint16_t ex[CK_EX_COUNT];
} ck_day_t;

typedef struct {
    uint32_t version;
    int32_t start, today; /* start: 领养日，当天没完成不算漏 */
    uint32_t goal_steps;
    uint16_t goal_ex[CK_EX_COUNT], goal_workout_min;
    uint8_t flags[CK_HISTORY]; /* 按 day % CK_HISTORY */
    ck_day_t detail[CK_DETAIL]; /* 按 day % CK_DETAIL */
} checkin_t;

typedef enum { CK_FINE, CK_LISTLESS, CK_SULKING, CK_RUNAWAY } ck_stage_t; /* 连漏 0 / 1 / 2 / 3 天以上 */

void ck_init(checkin_t *c, int32_t day);
void ck_tick(checkin_t *c, int32_t day); /* 经常调用；日期倒退时忽略 */
/* 以下返回 true 表示这一下刚好让当天打卡完成（播放庆祝，离家的猫也在此时回来） */
bool ck_steps(checkin_t *c, uint32_t n);
bool ck_exercise(checkin_t *c, int kind, uint16_t amount);
/* 手机"健康"里某一天的总量（不是增量），可重复传，也可补传最近一周 */
bool ck_phone(checkin_t *c, int32_t day, uint32_t steps, uint16_t workout_min);
bool ck_rest(checkin_t *c); /* 今天用休息卡；每周（周一起）一张，用过或今天已完成则返回 false */

uint32_t ck_day_steps(const checkin_t *c, int32_t day);
bool ck_is_done(const checkin_t *c, int32_t day);
bool ck_is_rest(const checkin_t *c, int32_t day);
float ck_progress(const checkin_t *c); /* 0..1，步数和动作各占一半 */
int ck_misses(const checkin_t *c);     /* 截至昨天连续漏了几天；今天完成即为 0 */
int ck_streak(const checkin_t *c);     /* 连续打卡天数，休息日不中断也不计入 */
ck_stage_t ck_stage(const checkin_t *c);
