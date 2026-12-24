/* 小猫的钱包和商店。步数换金币，打卡有奖金；小猫另有自己的零花钱。
   纯 C，整个状态可直接存盘。 */
#pragma once
#include "growth.h"

#define SHOP_VERSION 1
#define SHOP_STEPS 100  /* 每 100 步 1 枚金币 */
#define SHOP_BONUS 20   /* 当天打卡完成的奖金 */
#define SHOP_FOOD_MAX 9 /* 每种吃的最多囤几份 */
#define ITEMS 16        /* 每家店 4 件：小吃 0-3，玩具 4-7，家具 8-11，服装 12-15 */
#define ITEM_FOOD 4     /* 编号小于它的是吃的，会吃完；其余买一次就一直有 */
#define ITEM_WEAR 12    /* 从它开始是穿戴 */

typedef struct { const char *name; uint16_t price; } item_t;
extern const item_t items[ITEMS];

typedef struct {
    uint32_t version, rng;
    int32_t today, treat_day;
    uint32_t coins, pocket, earned; /* 金币；小猫自己的零花钱；一共赚过多少 */
    uint32_t credited[CK_DETAIL];   /* 最近几天已经换过的步数，按 day % CK_DETAIL */
    uint8_t bonus;                  /* 位图，第 0 位是今天：发过奖金 */
    uint8_t have[ITEMS];
    uint8_t wear;                   /* 0 不戴，否则是商品编号 */
    uint8_t wish;                   /* 今天想要的东西 */
} shop_t;

typedef enum { BUY_OK, BUY_WISH, BUY_POOR, BUY_FULL } buy_t; /* BUY_WISH: 买到了它今天想要的 */

void shop_init(shop_t *s, int32_t day, uint32_t seed);
void shop_update(shop_t *s, const checkin_t *c); /* 经常调用：把新走的步数换成金币，含手机补传的 */
buy_t shop_buy(shop_t *s, growth_t *g, int item);
int shop_eat(shop_t *s);   /* 从冰箱拿一份吃的，返回编号，没有则 -1 */
int shop_treat(shop_t *s); /* 小猫用零花钱给自己买一份零食（每天最多一次，当场吃掉），没买则 -1 */
bool shop_wear(shop_t *s, int item); /* 戴上或摘下 */
