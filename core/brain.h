/* 猫的脑子：自己过日子，盯着你运动。纯 C，不依赖硬件；整个状态可直接存盘。
   时间一律用"本地秒"（unix 时间 + 时区）。时间没校准前不要调用 brain_update。
   表情编号用 face/cat_face.h 的 CAT_*。 */
#pragma once
#include "checkin.h"

#define BRAIN_VERSION 2

typedef struct {
    uint8_t quiet_from, quiet_to; /* 勿扰（也是它睡觉）的时段，小时 */
    uint8_t evening;              /* 几点起还没达标就开始催 */
    uint8_t sit_min;              /* 久坐多少分钟来叫你，0 不叫 */
} brain_cfg_t;

/* 为什么是现在这个样子（调试、网页显示用） */
typedef enum {
    WHY_IDLE, WHY_ASLEEP, WHY_NAP, WHY_WAKING, WHY_REACT, WHY_WORKOUT, WHY_AWAY, WHY_LISTLESS, WHY_SULKING, WHY_WAITING,
    WHY_LONELY, WHY_BORED, WHY_TIRED, WHY_RESTDAY, WHY_COUNT
} brain_why_t;

/* 一次性的动静：发声、点亮屏幕。读走就清掉 */
typedef enum {
    SAY_NONE, SAY_NAG1, SAY_NAG2, SAY_NAG3, /* 轻轻叫、叫、大声叫 */
    SAY_CHEER,   /* 打卡完成 */
    SAY_BACK,    /* 被找回来了 */
    SAY_LEFT,    /* 离家出走（无声，只留字条） */
    SAY_MORNING, /* 早上好 */
    SAY_WAIT,    /* 到你平时运动的时间了 */
    SAY_PURR, SAY_OUCH, SAY_GROWL,
    SAY_MISS,    /* 想你了 */
    SAY_COUNT
} brain_say_t;

typedef enum { TRAIT_PLAIN, TRAIT_LIVELY, TRAIT_CLINGY, TRAIT_SASSY } brain_trait_t;

typedef struct {
    uint32_t version;
    brain_cfg_t cfg;
    int64_t now;
    float energy, fun, love;      /* 0..1 */
    float annoy;                  /* 最近被戳的程度，几分钟消退 */
    float lively, clingy, sassy;  /* 性格，0..1，每天慢慢变 */
    float habit[24];              /* 你习惯在几点运动 */
    float likes[CK_EX_COUNT];     /* 你常做哪项 */
    uint32_t active_hours;        /* 今天哪些小时动过，位图 */
    uint16_t hour_steps, strokes, pokes; /* 本小时的步数；今天摸了、戳了几次 */
    int64_t moved_at;             /* 上次走动 */
    int64_t up_until;             /* 被叫醒后，到这时才会再睡 */
    int64_t woke_at, nag_at, miss_at, react_until, workout_seen;
    int32_t cheered_day, waited_day, slot;
    int16_t react, idle;          /* CAT_* */
    uint8_t nag, say;
    int8_t workout;               /* 正在做的动作 CK_*，-1 没有 */
    bool asleep, napping, away, sat; /* sat: 这次久坐已经叫过 3 遍了 */
    uint32_t rng;
} brain_t;

typedef struct {
    int mood;
    brain_why_t why;
    bool away;
    float ring;    /* 进度圈，负数不显示 */
    int suggest;   /* 建议做的动作 CK_* */
} brain_out_t;

void brain_init(brain_t *b, int64_t now, uint32_t seed);
void brain_update(brain_t *b, checkin_t *c, int64_t now); /* 经常调用；关机再久也会补上 */
void brain_get(const brain_t *b, const checkin_t *c, brain_out_t *out);
brain_say_t brain_say(brain_t *b); /* 取走一次性的动静 */

void brain_stroke(brain_t *b);
void brain_poke(brain_t *b);
void brain_play(brain_t *b);                       /* 陪它玩时，每抓到一次玩具调用一次 */
void brain_steps(brain_t *b, checkin_t *c, uint32_t n);
void brain_workout(brain_t *b, int kind);          /* 开始某项运动；-1 结束 */
void brain_exercise(brain_t *b, checkin_t *c, int kind, uint16_t amount);

void brain_show(brain_t *b, int mood, int secs);    /* 外面的喜事（长大、收到礼物）：它醒着在家才表现 */
int brain_usual_hour(const brain_t *b);            /* 你平时几点运动，-1 还不知道 */
brain_trait_t brain_trait(const brain_t *b);
