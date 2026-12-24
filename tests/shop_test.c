#include "shop.h"
#include <stdio.h>
#include <string.h>
static int checks, failed;
#define ok(x) do { checks++; if (!(x)) failed++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } while (0)

int main(void)
{
    checkin_t c; growth_t g; shop_t s;
    ck_init(&c, 1000), growth_init(&g, 1000, 7), shop_init(&s, 1000, 7);
    shop_update(&s, &c);
    ok(s.coins == 0 && s.wish >= ITEM_FOOD && s.wish < ITEMS && shop_treat(&s) == -1);
    ok(shop_buy(&s, &g, 0) == BUY_POOR && shop_buy(&s, &g, -1) == BUY_FULL && shop_buy(&s, &g, ITEMS) == BUY_FULL);
    for (int i = 0; i < 100; i++) ck_steps(&c, 37), shop_update(&s, &c); /* 零碎的步数不丢 */
    ok(s.coins == 37 && s.pocket == 3);
    ck_phone(&c, 1000, 3000, 0), shop_update(&s, &c); ok(s.coins == 37); /* 手机较小，不重复算 */
    ck_phone(&c, 1000, 6000, 0), shop_update(&s, &c); ok(s.coins == 60);
    ck_exercise(&c, CK_SQUAT, 20), shop_update(&s, &c), shop_update(&s, &c); ok(s.coins == 80 && s.pocket == 8); /* 奖金只发一次 */
    ok(shop_treat(&s) == 0 && s.pocket == 0 && s.coins == 80 && s.have[0] == 3); /* 花自己的钱，不动金币 */
    s.pocket = 50; ok(shop_treat(&s) == -1); /* 一天一次 */
    s.wish = 5; ok(shop_buy(&s, &g, 4) == BUY_OK && s.coins == 50 && s.have[4] == 1 && shop_buy(&s, &g, 4) == BUY_FULL && s.coins == 50);
    s.coins = 60; uint32_t p = g.points; ok(shop_buy(&s, &g, 5) == BUY_WISH && g.points == p + 5 && s.coins == 0);
    s.coins = 1000; for (int i = 0; i < 6; i++) ok(shop_buy(&s, &g, 0) == BUY_OK);
    ok(shop_buy(&s, &g, 0) == BUY_FULL); for (int i = 0; i < 9; i++) ok(shop_eat(&s) == 0);
    ok(shop_eat(&s) == -1);
    ok(!shop_wear(&s, 12) && !shop_wear(&s, 4)); shop_buy(&s, &g, 12); ok(shop_wear(&s, 12) && s.wear == 12 && shop_wear(&s, 12) && s.wear == 0);
    /* 补传、隔很多天 */
    uint32_t k = s.coins; ck_tick(&c, 1003), shop_update(&s, &c); ck_phone(&c, 1002, 5050, 0), shop_update(&s, &c), shop_update(&s, &c); ok(s.coins == k + 50);
    ck_tick(&c, 1100), shop_update(&s, &c); ok(s.coins == k + 50); ck_steps(&c, 200), shop_update(&s, &c); ok(s.coins == k + 52);
    /* 每天达标，买到想要的就买：多少天能买齐 */
    int worst = 0;
    for (uint32_t seed = 1; seed <= 500; seed++) {
        ck_init(&c, 2000), growth_init(&g, 2000, seed), shop_init(&s, 2000, seed); int all = 0; uint32_t spent = 0;
        for (int d = 0; d < 60 && !all; d++) {
            ck_tick(&c, 2000 + d); ck_steps(&c, 6000), ck_exercise(&c, CK_SQUAT, 20), shop_update(&s, &c);
            ok(s.wish < ITEMS && !(s.wish >= ITEM_FOOD && s.have[s.wish]));
            for (int i = ITEM_FOOD; i < ITEMS; i++) if (shop_buy(&s, &g, i) <= BUY_WISH) spent += items[i].price;
            shop_treat(&s); all = d + 1; for (int i = ITEM_FOOD; i < ITEMS; i++) if (!s.have[i]) all = 0;
            ok(s.earned == 80u * (uint32_t)(d + 1) && s.coins + spent == s.earned);
        }
        ok(all); if (all > worst) worst = all;
    }
    printf("%d checks, %d failed, state %zu bytes; 天天达标 %d 天买齐\n", checks, failed, sizeof s, worst);
    return failed != 0;
}
