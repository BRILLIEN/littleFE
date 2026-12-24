#include "growth.h"
#include <string.h>

#define WINDOW 8 /* 和 CK_DETAIL 一致：手机最多补传这么多天 */
_Static_assert(CK_DETAIL == WINDOW, "");

const unlock_t unlocks[UN_COUNT] = {
    [UN_BAND] = {"运动头带", BY_TOTAL, 1},   [UN_BELL] = {"铃铛项圈", BY_STREAK, 3},  [UN_FLOWER] = {"小花", BY_TOTAL, 7},
    [UN_GLASSES] = {"圆眼镜", BY_STREAK, 7}, [UN_STICKER] = {"星星贴纸", BY_TOTAL, 14}, [UN_CROWN] = {"皇冠", BY_STREAK, 21},
    [UN_HEARTS] = {"爱心花纹", BY_GIFTS, 6}, [UN_STARRY] = {"星空花纹", BY_TOTAL, 30},
};
const gift_t gift_list[GIFTS] = {
    {"落叶", 0}, {"小石子", 0}, {"羽毛", 0}, {"毛线球", 0}, {"松果", 0},
    {"贝壳", 1}, {"小鱼干", 1}, {"四叶草", 1}, {"玻璃珠", 1},
    {"流星碎片", 2}, {"金铃铛", 2}, {"月亮石", 2},
};
const feature_t features[FE_COUNT] = { /* 天天打卡约在第 2、5、8、13、18、26、35、48 天 */
    [FE_DICE] = {"骰子和抛硬币", 20}, [FE_BALL] = {"滚球游戏", 60},   [FE_BADGE] = {"电子胸牌", 115},    [FE_ORACLE] = {"神奇 8 号球", 200},
    [FE_MAZE] = {"迷宫", 300},        [FE_POMODORO] = {"陪你专注", 450}, [FE_TICTACTOE] = {"井字棋", 650}, [FE_REMOTE] = {"电脑遥控", 900},
};

static uint32_t rnd(growth_t *g, uint32_t n)
{
    g->rng ^= g->rng << 13, g->rng ^= g->rng >> 17, g->rng ^= g->rng << 5;
    return g->rng % n;
}

void growth_init(growth_t *g, int32_t day, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->version = GROWTH_VERSION, g->today = day, g->stroke_day = day, g->play_day = day - 1, g->rng = seed ? seed : 1, g->level = 1;
}

uint32_t growth_level_at(int l) { return l >= 2 && l <= LEVELS ? features[l - 2].points : 0; }
int growth_level(const growth_t *g)
{
    int l = LEVELS;
    while (l > 1 && g->points < growth_level_at(l)) l--;
    return l;
}
bool growth_feature(const growth_t *g, int f) { return f >= 0 && f < FE_COUNT && g->points >= features[f].points; }
int growth_kinds(const growth_t *g)
{
    int n = 0;
    for (int i = 0; i < GIFTS; i++) n += g->gifts[i] > 0;
    return n;
}
int growth_have(const growth_t *g, int u)
{
    if (u < 0 || u >= UN_COUNT) return 0;
    return unlocks[u].by == BY_TOTAL ? g->total : unlocks[u].by == BY_STREAK ? g->best_streak : growth_kinds(g);
}
bool growth_unlocked(const growth_t *g, int u) { return u >= 0 && u < UN_COUNT && g->unlocked >> u & 1; }

void growth_stroke(growth_t *g, int32_t day)
{
    if (day != g->stroke_day) g->stroke_day = day, g->strokes = 0;
    if (g->strokes < 3) g->strokes++, g->points++;
}

bool growth_play(growth_t *g, int32_t day)
{
    if (day <= g->play_day) return false;
    g->play_day = day, g->points += 3;
    return true;
}

/* 走得越多越容易拿到好东西：6000 步时 稀有 20%、传说 3%；12000 步以上 稀有 45%、传说 15% */
static int draw_gift(growth_t *g, uint32_t steps)
{
    uint32_t k = steps <= 6000 ? 0 : steps >= 12000 ? 100 : (steps - 6000) / 60, r = rnd(g, 100);
    int tier = r < 3 + 12 * k / 100 ? 2 : r < 3 + 20 + 37 * k / 100 ? 1 : 0, got = 0;
    for (int tries = 0; tries < 3; tries++) { /* 尽量给没见过的 */
        do got = (int)rnd(g, GIFTS); while (gift_list[got].tier != tier);
        if (!g->gifts[got]) break;
    }
    return got;
}

grow_event_t growth_update(growth_t *g, const checkin_t *c, bool awake)
{
    if (c->today > g->today) {
        int gap = c->today - g->today;
        g->counted = gap >= WINDOW ? 0 : (uint8_t)(g->counted << gap);
        g->gifted = gap >= WINDOW ? 0 : (uint8_t)(g->gifted << gap);
        g->today = c->today;
    }
    /* 新完成的打卡，含手机补传的 */
    for (int back = WINDOW - 1; back >= 0; back--) {
        if (g->counted >> back & 1 || !ck_is_done(c, c->today - back)) continue;
        g->counted |= (uint8_t)(1 << back);
        int streak = ck_streak(c), add = 10 + (streak < 7 ? streak : 7); /* 连续越久每天越多，一周封顶 */
        if (g->total < UINT16_MAX) g->total++;
        if (streak > g->best_streak) g->best_streak = (uint16_t)streak;
        g->points += (uint32_t)add;
        return (grow_event_t){GROW_POINTS, add, true};
    }
    if (growth_level(g) > g->level) return (grow_event_t){GROW_LEVEL, ++g->level, true};
    for (int i = 0; i < UN_COUNT; i++)
        if (!growth_unlocked(g, i) && growth_have(g, i) >= unlocks[i].n) {
            g->unlocked |= (uint16_t)(1 << i);
            return (grow_event_t){GROW_UNLOCK, i, true};
        }
    /* 达标的第二天早上，它叼一件东西回来 */
    if (awake)
        for (int back = WINDOW - 1; back >= 1; back--) {
            if (g->gifted >> back & 1 || !ck_is_done(c, c->today - back)) continue;
            g->gifted |= (uint8_t)(1 << back);
            int id = draw_gift(g, ck_day_steps(c, c->today - back));
            bool fresh = !g->gifts[id];
            if (g->gifts[id] < UINT8_MAX) g->gifts[id]++;
            if (!fresh) g->points += 3; /* 重复的换成长值 */
            return (grow_event_t){GROW_GIFT, id, fresh};
        }
    return (grow_event_t){GROW_NONE, 0, false};
}
