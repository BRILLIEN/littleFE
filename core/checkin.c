#include "checkin.h"
#include <string.h>

static bool known(const checkin_t *c, int32_t d) { return d >= c->start && d <= c->today && d > c->today - CK_HISTORY; }
static bool detailed(const checkin_t *c, int32_t d) { return known(c, d) && d > c->today - CK_DETAIL; }

void ck_init(checkin_t *c, int32_t day)
{
    memset(c, 0, sizeof *c);
    c->version = CK_VERSION;
    c->start = c->today = day;
    c->goal_steps = 6000;
    c->goal_ex[CK_SQUAT] = 20, c->goal_ex[CK_JACK] = 30, c->goal_ex[CK_ROPE] = 100;
    c->goal_ex[CK_STRETCH] = c->goal_ex[CK_PLANK] = 60;
    c->goal_workout_min = 20;
}

void ck_tick(checkin_t *c, int32_t day)
{
    if (day <= c->today) return;
    int32_t gap = day - c->today;
    if (gap >= CK_HISTORY) memset(c->flags, 0, sizeof c->flags);
    else for (int32_t d = c->today + 1; d <= day; d++) c->flags[d % CK_HISTORY] = 0;
    if (gap >= CK_DETAIL) memset(c->detail, 0, sizeof c->detail);
    else for (int32_t d = c->today + 1; d <= day; d++) memset(&c->detail[d % CK_DETAIL], 0, sizeof c->detail[0]);
    c->today = day;
}

/* 板子和手机记的是同一段路，取大的，不相加 */
static uint32_t steps_of(const ck_day_t *d) { return d->board_steps > d->phone_steps ? d->board_steps : d->phone_steps; }

static float ratio(uint32_t v, uint32_t goal) { return !goal || v >= goal ? 1.0f : (float)v / goal; }

static float ex_ratio(const checkin_t *c, const ck_day_t *d) /* 完成度最高的一项 */
{
    float best = ratio(d->phone_workout_min, c->goal_workout_min);
    for (int i = 0; i < CK_EX_COUNT; i++) {
        float r = ratio(d->ex[i], c->goal_ex[i]);
        if (r > best) best = r;
    }
    return best;
}

/* 完成后就锁定：之后调高目标也不会收回 */
static bool settle(checkin_t *c, int32_t day)
{
    uint8_t *f = &c->flags[day % CK_HISTORY];
    const ck_day_t *d = &c->detail[day % CK_DETAIL];
    if (*f & CK_F_DONE || steps_of(d) < c->goal_steps || ex_ratio(c, d) < 1) return false;
    *f |= CK_F_DONE;
    return true;
}

bool ck_steps(checkin_t *c, uint32_t n)
{
    c->detail[c->today % CK_DETAIL].board_steps += n;
    return settle(c, c->today);
}

bool ck_exercise(checkin_t *c, int kind, uint16_t amount)
{
    if (kind < 0 || kind >= CK_EX_COUNT) return false;
    uint16_t *v = &c->detail[c->today % CK_DETAIL].ex[kind];
    *v = amount > UINT16_MAX - *v ? UINT16_MAX : (uint16_t)(*v + amount);
    return settle(c, c->today);
}

bool ck_phone(checkin_t *c, int32_t day, uint32_t steps, uint16_t workout_min)
{
    if (!detailed(c, day)) return false;
    ck_day_t *d = &c->detail[day % CK_DETAIL];
    d->phone_steps = steps, d->phone_workout_min = workout_min;
    return settle(c, day);
}

static int32_t monday(int32_t day) { return day - (day + 3) % 7; } /* 1970-01-01 是周四 */

bool ck_rest(checkin_t *c)
{
    if (ck_is_done(c, c->today)) return false;
    for (int32_t d = monday(c->today); d <= c->today; d++)
        if (ck_is_rest(c, d)) return false;
    c->flags[c->today % CK_HISTORY] |= CK_F_REST;
    return true;
}

uint32_t ck_day_steps(const checkin_t *c, int32_t day) { return detailed(c, day) ? steps_of(&c->detail[day % CK_DETAIL]) : 0; }
bool ck_is_done(const checkin_t *c, int32_t day) { return known(c, day) && c->flags[day % CK_HISTORY] & CK_F_DONE; }
bool ck_is_rest(const checkin_t *c, int32_t day) { return known(c, day) && c->flags[day % CK_HISTORY] & CK_F_REST; }

float ck_progress(const checkin_t *c)
{
    if (ck_is_done(c, c->today)) return 1;
    const ck_day_t *d = &c->detail[c->today % CK_DETAIL];
    return (ratio(steps_of(d), c->goal_steps) + ex_ratio(c, d)) / 2;
}

/* 都从日历推算，不另存状态：手机补传了昨天的运动，猫的状态会自动改正 */
int ck_misses(const checkin_t *c)
{
    int n = 0;
    if (ck_is_done(c, c->today)) return 0;
    for (int32_t d = c->today - 1; d > c->start && known(c, d) && !ck_is_done(c, d); d--) n += !ck_is_rest(c, d);
    return n;
}

int ck_streak(const checkin_t *c)
{
    int n = ck_is_done(c, c->today);
    for (int32_t d = c->today - 1; known(c, d) && (ck_is_done(c, d) || ck_is_rest(c, d)); d--) n += ck_is_done(c, d);
    return n;
}

ck_stage_t ck_stage(const checkin_t *c)
{
    int n = ck_misses(c);
    return n >= 3 ? CK_RUNAWAY : (ck_stage_t)n;
}
