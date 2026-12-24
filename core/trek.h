/* 散步探险：你真实走的步数攒起来，猫在地图上走掉。步数一比一，不会过期（最多攒一圈）。
   纯 C，整个状态可直接存盘。 */
#pragma once
#include "growth.h"

#define TREK_VERSION 1
#define TREK_PLACES 6
#define TREK_FRIENDS (TREK_PLACES * 2)
#define TREK_LEG 2500                      /* 每隔这么多步停一次 */
#define TREK_PLACE_STEPS (TREK_LEG * 4)    /* 每个地方依次：到达、遇见、捡到、遇见 */
#define TREK_LAP (TREK_PLACE_STEPS * TREK_PLACES)

extern const char *const trek_places[TREK_PLACES];
extern const char *const trek_friends[TREK_FRIENDS]; /* 第 p 个地方是 2p 和 2p+1 */

typedef struct {
    uint32_t version, rng;
    int32_t today;
    uint32_t pos, bank;           /* 一共走了多少；攒着还没走的 */
    uint32_t credited[CK_DETAIL]; /* 最近几天已经攒进来的步数，按 day % CK_DETAIL */
    uint16_t met;                 /* 位图：遇见过的朋友 */
    uint8_t seen;                 /* 位图：到过的地方 */
} trek_t;

typedef enum { TREK_NONE, TREK_PLACE, TREK_FRIEND, TREK_GIFT } trek_kind_t;
typedef struct { trek_kind_t kind; int id; bool fresh; } trek_event_t; /* id: 地方/朋友/礼物 */

void trek_init(trek_t *t, int32_t day, uint32_t seed);
void trek_update(trek_t *t, const checkin_t *c); /* 经常调用：把新走的步数攒进来，含手机补传的 */
/* 往前走最多 n 步，步数不够或到了停的地方就停下。到站时返回遇到了什么；礼物和成长值直接记进 g */
trek_event_t trek_walk(trek_t *t, growth_t *g, uint32_t n);
int trek_place(const trek_t *t);          /* 现在在哪个地方 */
uint32_t trek_to_next(const trek_t *t);   /* 离下一站还有几步 */
