#include "trek.h"
#include <stdio.h>
#include <string.h>
static int checks, failed;
#define ok(x) do { checks++; if (!(x)) failed++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } while (0)

int main(void)
{
    checkin_t c; growth_t g; trek_t t;
    ck_init(&c, 1000), growth_init(&g, 1000, 7), trek_init(&t, 1000, 7);
    trek_update(&t, &c);
    ok(t.bank == 0 && trek_walk(&t, &g, 500).kind == TREK_NONE && t.pos == 0); /* 没走路就走不动 */
    ck_steps(&c, 2000), trek_update(&t, &c), trek_update(&t, &c);
    ok(t.bank == 2000); /* 不重复算 */
    ok(trek_walk(&t, &g, 9999).kind == TREK_NONE && t.pos == 2000 && t.bank == 0 && trek_to_next(&t) == 500);
    ck_steps(&c, 1000), trek_update(&t, &c);
    trek_event_t e = trek_walk(&t, &g, 9999);
    ok(e.kind == TREK_FRIEND && e.id == 0 && e.fresh && t.pos == 2500 && t.bank == 500); /* 到站就停，剩下的留着 */
    /* 手机：同一天取较大值，补传前几天 */
    ck_phone(&c, 1000, 4000, 0), trek_update(&t, &c); ok(t.bank == 1500);
    ck_phone(&c, 1000, 3500, 0), trek_update(&t, &c); ok(t.bank == 1500);
    ck_tick(&c, 1003), trek_update(&t, &c); ok(t.bank == 1500);
    ck_phone(&c, 1002, 5000, 0), trek_update(&t, &c), trek_update(&t, &c); ok(t.bank == 6500);
    ck_tick(&c, 1030), trek_update(&t, &c); ok(t.bank == 6500); /* 隔很多天 */
    ck_steps(&c, 100), trek_update(&t, &c); ok(t.bank == 6600);
    ck_steps(&c, 500000), trek_update(&t, &c); ok(t.bank == TREK_LAP); /* 最多攒一圈 */

    /* 每天 6000 步走 40 天：步数一步不丢，顺序正确，两圈集齐 */
    for (uint32_t seed = 1; seed <= 300; seed++) {
        ck_init(&c, 2000), growth_init(&g, 2000, seed), trek_init(&t, 2000, seed);
        uint32_t total = 0, stops = 0; int first_lap = 0;
        for (int d = 0; d < 20; d++) {
            ck_tick(&c, 2000 + d);
            for (int h = 0; h < 6; h++) ck_steps(&c, 1000), total += 1000, trek_update(&t, &c);
            uint32_t before = t.pos, was = t.bank; int guard = 0;
            while (t.bank && guard++ < 1000) {
                uint32_t p = g.points; uint8_t had[GIFTS]; memcpy(had, g.gifts, sizeof had);
                e = trek_walk(&t, &g, 1 + (seed * 37 + (uint32_t)guard * 91) % 700);
                if (e.kind == TREK_NONE) { ok(g.points == p); continue; }
                stops++;
                ok(t.pos == stops * TREK_LEG);
                ok(e.kind == (stops % 4 == 0 ? TREK_PLACE : stops % 4 == 2 ? TREK_GIFT : TREK_FRIEND));
                ok(e.id >= 0 && e.id < (e.kind == TREK_PLACE ? TREK_PLACES : TREK_FRIENDS));
                if (e.kind == TREK_PLACE) ok(e.id == trek_place(&t) && e.fresh == (stops / 4 < TREK_PLACES));
                if (e.kind == TREK_GIFT) ok(e.fresh == !had[e.id] && g.gifts[e.id] == had[e.id] + 1);
                if (stops == 24) first_lap = growth_kinds(&g);
            }
            ok(t.pos - before == was);
        }
        ok(t.pos == total && t.pos == 2 * TREK_LAP);
        ok(first_lap == 6 && growth_kinds(&g) == GIFTS && t.met == 0xFFF && t.seen == 0x3F);
    }
    printf("%d checks, %d failed, state %zu bytes\n", checks, failed, sizeof t);
    return failed != 0;
}
