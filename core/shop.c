#include "shop.h"
#include <string.h>

const item_t items[ITEMS] = {
    {"小鱼干", 8},     {"猫条", 12},       {"鲷鱼烧", 18},   {"三文鱼罐头", 30},
    {"纸箱", 30},      {"发条老鼠", 60},   {"泡泡机", 90},   {"小钢琴", 150},
    {"星星串灯", 100}, {"懒人沙发", 180},  {"鱼缸", 260},    {"蓝色地毯", 140},
    {"红围巾", 60},    {"蝴蝶结", 50},     {"草帽", 80},     {"墨镜", 120},
};

static uint32_t rnd(shop_t *s, uint32_t n)
{
    s->rng ^= s->rng << 13, s->rng ^= s->rng >> 17, s->rng ^= s->rng << 5;
    return s->rng % n;
}

/* 每天想要一件还没有的；都有了就想吃的 */
static void new_wish(shop_t *s)
{
    int left[ITEMS], n = 0;
    for (int i = ITEM_FOOD; i < ITEMS; i++)
        if (!s->have[i]) left[n++] = i;
    s->wish = (uint8_t)(n ? left[rnd(s, (uint32_t)n)] : (int)rnd(s, ITEM_FOOD));
}

void shop_init(shop_t *s, int32_t day, uint32_t seed)
{
    memset(s, 0, sizeof *s);
    s->version = SHOP_VERSION, s->today = day, s->treat_day = day - 1, s->rng = seed ? seed : 1;
    s->have[0] = 3; /* 刚到家时冰箱里有几条小鱼干 */
    new_wish(s);
}

static void earn(shop_t *s, uint32_t n)
{
    s->pocket += (s->earned + n) / 10 - s->earned / 10; /* 你每赚 10 枚，它另得 1 枚零花钱 */
    s->earned += n, s->coins += n;
}

void shop_update(shop_t *s, const checkin_t *c)
{
    if (c->today > s->today) {
        int gap = c->today - s->today;
        for (int i = 1; i <= gap && i <= CK_DETAIL; i++) s->credited[(c->today - i + 1) % CK_DETAIL] = 0;
        s->bonus = gap >= CK_DETAIL ? 0 : (uint8_t)(s->bonus << gap);
        s->today = c->today;
        new_wish(s);
    }
    for (int back = 0; back < CK_DETAIL; back++) {
        int32_t day = c->today - back;
        if (day < c->start) break;
        uint32_t steps = ck_day_steps(c, day), *k = &s->credited[day % CK_DETAIL];
        if (steps > *k) earn(s, steps / SHOP_STEPS - *k / SHOP_STEPS), *k = steps;
        if (ck_is_done(c, day) && !(s->bonus >> back & 1)) s->bonus |= (uint8_t)(1 << back), earn(s, SHOP_BONUS);
    }
}

buy_t shop_buy(shop_t *s, growth_t *g, int i)
{
    if (i < 0 || i >= ITEMS || s->have[i] >= (i < ITEM_FOOD ? SHOP_FOOD_MAX : 1)) return BUY_FULL;
    if (s->coins < items[i].price) return BUY_POOR;
    s->coins -= items[i].price, s->have[i]++;
    if (i != s->wish) return BUY_OK;
    g->points += 5;
    s->wish = ITEMS; /* 今天的愿望实现了 */
    return BUY_WISH;
}

int shop_eat(shop_t *s)
{
    for (int i = 0; i < ITEM_FOOD; i++)
        if (s->have[i]) return s->have[i]--, i;
    return -1;
}

int shop_treat(shop_t *s)
{
    if (s->treat_day >= s->today || s->pocket < items[0].price) return -1;
    int n = 1;
    while (n < ITEM_FOOD && items[n].price <= s->pocket) n++;
    int i = (int)rnd(s, (uint32_t)n);
    s->pocket -= items[i].price, s->treat_day = s->today;
    return i;
}

bool shop_wear(shop_t *s, int i)
{
    if (i < ITEM_WEAR || i >= ITEMS || !s->have[i]) return false;
    s->wear = (uint8_t)(s->wear == i ? 0 : i);
    return true;
}
