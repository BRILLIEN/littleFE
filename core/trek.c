#include "trek.h"
#include <string.h>

const char *const trek_places[TREK_PLACES] = {"小镇", "公园", "松林", "河边", "海滩", "星星山"};
const char *const trek_friends[TREK_FRIENDS] = {"鸽子", "柴犬", "蝴蝶", "松鼠", "刺猬", "猫头鹰", "鸭子", "青蛙", "螃蟹", "海鸥", "山羊", "狐狸"};
/* 每个地方能捡到的两样，后一样少见些；编号见 gift_list */
static const uint8_t finds[TREK_PLACES][2] = {{3, 10}, {0, 7}, {4, 2}, {1, 6}, {5, 8}, {9, 11}};

void trek_init(trek_t *t, int32_t day, uint32_t seed)
{
    memset(t, 0, sizeof *t);
    t->version = TREK_VERSION, t->today = day, t->rng = seed ? seed : 1, t->seen = 1; /* 从小镇出发 */
}

void trek_update(trek_t *t, const checkin_t *c)
{
    if (c->today > t->today) {
        int gap = c->today - t->today;
        for (int i = 1; i <= gap && i <= CK_DETAIL; i++) t->credited[(c->today - i + 1) % CK_DETAIL] = 0;
        t->today = c->today;
    }
    for (int back = 0; back < CK_DETAIL; back++) {
        int32_t day = c->today - back;
        if (day < c->start) break;
        uint32_t s = ck_day_steps(c, day), *k = &t->credited[day % CK_DETAIL];
        if (s <= *k) continue;
        t->bank += s - *k, *k = s;
        if (t->bank > TREK_LAP) t->bank = TREK_LAP;
    }
}

int trek_place(const trek_t *t) { return (int)(t->pos / TREK_PLACE_STEPS % TREK_PLACES); }
uint32_t trek_to_next(const trek_t *t) { return TREK_LEG - t->pos % TREK_LEG; }

static int find(trek_t *t, growth_t *g, int place)
{
    t->rng ^= t->rng << 13, t->rng ^= t->rng >> 17, t->rng ^= t->rng << 5;
    int k = t->rng % 100 < 35;
    if (g->gifts[finds[place][k]] && !g->gifts[finds[place][!k]]) k = !k; /* 先给没见过的 */
    return finds[place][k];
}

trek_event_t trek_walk(trek_t *t, growth_t *g, uint32_t n)
{
    const trek_event_t none = {TREK_NONE, 0, false};
    uint32_t left = trek_to_next(t);
    if (n > t->bank) n = t->bank;
    if (n > left) n = left;
    t->pos += n, t->bank -= n;
    if (!n || n < left) return none;
    int place = trek_place(t), slot = (int)(t->pos / TREK_LEG % 4);
    if (slot == 0) {
        bool fresh = !(t->seen >> place & 1);
        t->seen |= (uint8_t)(1 << place);
        if (fresh) g->points += 10;
        return (trek_event_t){TREK_PLACE, place, fresh};
    }
    if (slot == 2) {
        int id = find(t, g, place);
        bool fresh = !g->gifts[id];
        if (g->gifts[id] < UINT8_MAX) g->gifts[id]++;
        if (!fresh) g->points += 3;
        return (trek_event_t){TREK_GIFT, id, fresh};
    }
    int id = place * 2 + (slot == 3);
    bool fresh = !(t->met >> id & 1);
    t->met |= (uint16_t)(1 << id);
    if (fresh) g->points += 3;
    return (trek_event_t){TREK_FRIEND, id, fresh};
}
