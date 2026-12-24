/* 成长：打卡攒成长值、长大、解锁配饰、收集它带回来的礼物。只增不减：漏打卡由 brain 表现，不扣成长。
   纯 C，整个状态可直接存盘。 */
#pragma once
#include "checkin.h"

#define GROWTH_VERSION 1
#define GIFTS 12

typedef enum { STAGE_KITTEN, STAGE_JUNIOR, STAGE_ADULT, STAGE_KING, STAGE_COUNT } grow_stage_t;

/* 解锁项；配饰和特殊花纹，编号对应 face 的 CAT_WEAR_* 和 CAT_PATTERN */
enum { UN_BAND, UN_BELL, UN_FLOWER, UN_GLASSES, UN_STICKER, UN_CROWN, UN_HEARTS, UN_STARRY, UN_COUNT };
typedef enum { BY_TOTAL, BY_STREAK, BY_GIFTS } unlock_by_t; /* 累计打卡、连续打卡、收集到的种类 */
typedef struct { const char *name; unlock_by_t by; int n; } unlock_t;
extern const unlock_t unlocks[UN_COUNT];

typedef struct { const char *name; uint8_t tier; } gift_t; /* tier: 0 普通 1 稀有 2 传说 */
extern const gift_t gift_list[GIFTS];

typedef struct {
    uint32_t version, rng;
    int32_t today, stroke_day;
    uint32_t points;
    uint16_t total, best_streak;
    uint16_t unlocked;       /* 位图 */
    uint8_t stage, strokes;
    uint8_t gifts[GIFTS];    /* 每种收到几个 */
    uint8_t counted, gifted; /* 最近 8 天的位图（第 0 位是今天）：算过成长、送过礼物 */
} growth_t;

typedef enum { GROW_NONE, GROW_POINTS, GROW_STAGE, GROW_UNLOCK, GROW_GIFT } grow_kind_t;
typedef struct { grow_kind_t kind; int id; bool fresh; } grow_event_t; /* id: 分数/阶段/解锁项/礼物；fresh: 第一次收到 */

void growth_init(growth_t *g, int32_t day, uint32_t seed);
/* 经常调用。一次最多给出一件事，返回 GROW_NONE 为止；awake: 它醒着且在家（礼物在早上送） */
grow_event_t growth_update(growth_t *g, const checkin_t *c, bool awake);
void growth_stroke(growth_t *g, int32_t day); /* 每天前 3 次抚摸各加 1 分 */

grow_stage_t growth_stage(const growth_t *g);
uint32_t growth_stage_at(int stage);          /* 到这个阶段需要的成长值 */
int growth_kinds(const growth_t *g);          /* 收集到几种礼物 */
int growth_have(const growth_t *g, int unlock); /* 解锁进度的当前值，和 unlocks[].n 比 */
bool growth_unlocked(const growth_t *g, int unlock);
