/* 板子和手机的联动：正常交接，再随机丢帧、断线、重启，检查猫不会丢、不会倒退成两只 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "aim.h"
#include "cat_face.h"
#include "pet.h"

static long checks, fails;
#define OK(x) do { checks++; if (!(x)) { if (fails++ < 20) printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

static const uint32_t LOOK[PET_LOOK] = {1, 2, 3, 4, 5, 6, 7, 8, 0, 100, 100, 0, 0};
static const int64_t T0 = 20000LL * 86400 + 9 * 3600;
/* 手机这一边的最小实现 */
static struct { uint8_t rx[PET_MSG]; int n, next; bool has; uint32_t lease; save_t s; uint8_t where, trusted; int cats, says, come, aims; uint32_t look[PET_LOOK]; } ph;
static pet_t P;
static int drop; /* 每帧丢失的百分比 */
static void fput(uint8_t *d, uint32_t v) { memcpy(d, &v, 4); }

static void to_board(uint8_t type, const uint8_t *d, int n)
{
    uint8_t f[256]; int room = P.frame_max - 2;
    for (int i = 0, at = 0; at < n || !i; i++) {
        int k = n - at < room ? n - at : room;
        f[0] = type, f[1] = (uint8_t)(i | (at + k >= n ? 128 : 0));
        if (k) memcpy(f + 2, d + at, (size_t)k);
        if (rand() % 100 >= drop) pet_rx(&P, f, k + 2);
        at += k;
    }
}
static uint8_t queue[400][256]; static int qlen[400], qn;
static void send(void *ctx, const uint8_t *f, int n) { (void)ctx; OK(n <= P.frame_max); if (qn < 400) memcpy(queue[qn], f, (size_t)n), qlen[qn++] = n; }
static bool auto_take = true;
static void phone_msg(uint8_t t, const uint8_t *d, int n)
{
    uint32_t v;
    if (t == MSG_INFO) {
        OK(n == 11); memcpy(&v, d + 3, 4); ph.trusted = d[1], ph.where = d[2];
        if (ph.has && (d[2] != PET_LENT || v != ph.lease)) ph.has = false; /* 板子说猫不归我了：放手 */
    } else if (t == MSG_CAT) {
        save_t s; OK(n == 9 + (int)sizeof s); memcpy(&s, d + 9, sizeof s);
        memcpy(&v, d + 5, 4); OK(v == save_crc(&s, sizeof s)); OK(save_ok(&s)); ph.cats++;
        if (d[0] && auto_take) { memcpy(&ph.lease, d + 1, 4), ph.s = s, ph.has = true; uint8_t g[4]; fput(g, ph.lease); to_board(MSG_GOT, g, 4); }
    } else if (t == MSG_SAY) ph.says++; else if (t == MSG_COME) ph.come++; else if (t == MSG_AIM) ph.aims++; else if (t == MSG_LOOK) memcpy(ph.look, d, sizeof ph.look);
}
static void pump(void)
{
    for (int i = 0; i < qn; i++) {
        uint8_t *f = queue[i]; int s = f[1] & 127, k = qlen[i] - 2;
        if (rand() % 100 < drop) continue;
        if (!s) ph.n = 0, ph.next = 0;
        if (s != ph.next) { ph.next = -1; continue; }
        memcpy(ph.rx + ph.n, f + 2, (size_t)k), ph.n += k, ph.next++;
        if (f[1] & 128) ph.next = -1, phone_msg(f[0], ph.rx, ph.n);
    }
    qn = 0;
}
static uint8_t key[16];
static void hello(int64_t t) { uint8_t d[25] = {PET_PROTO}; memcpy(d + 1, key, 16), memcpy(d + 17, &t, 8); to_board(MSG_HELLO, d, 25); pump(); }
static void sendcat(uint8_t type) { static uint8_t d[9 + sizeof(save_t)]; d[0] = 0, fput(d + 1, ph.lease), fput(d + 5, save_crc(&ph.s, sizeof ph.s)); memcpy(d + 9, &ph.s, sizeof ph.s); to_board(type, d, sizeof d); pump(); }
static void act(int a, int32_t x, int32_t y) { uint8_t d[9] = {(uint8_t)a}; fput(d + 1, (uint32_t)x), fput(d + 5, (uint32_t)y); to_board(MSG_ACT, d, 9); pump(); }
static void phone_live(int64_t now) { brain_update(&ph.s.b, &ph.s.c, now); while (growth_update(&ph.s.g, &ph.s.c, true).kind) {} }
static void wait(int64_t ms) { pet_tick(&P, P.ms + ms); pump(); }
static void born(void)
{
    pet_init(&P, LOOK, send, NULL), memset(&ph, 0, sizeof ph), qn = 0;
    pet_set_time(&P, T0); ck_init(&P.c, (int32_t)(T0 / 86400)); brain_init(&P.b, T0, 7); growth_init(&P.g, (int32_t)(T0 / 86400), 7); P.where = PET_HOME;
    for (int i = 0; i < 16; i++) key[i] = (uint8_t)(i * 7 + 1);
}

static void basics(void)
{
    born(); pet_link_up(&P, 185);
    hello(T0 + 9999); OK(!ph.trusted && P.asking); OK(pet_now(&P) < T0 + 10); /* 陌生手机不能改时间 */
    to_board(MSG_TAKE, NULL, 0); pump(); OK(!ph.has && P.where == PET_HOME); act(ACT_STEPS, 500, 0); OK(!ck_day_steps(&P.c, P.c.today));
    wait(61000); OK(!P.asking); hello(T0); pet_confirm(&P); pump(); OK(ph.trusted && P.nkeys == 1 && ph.look[3] == 4);
    act(ACT_STEPS, 500, 0); OK(ck_day_steps(&P.c, P.c.today) == 500); wait(10); OK(ph.cats > 0);
    act(ACT_CFG, 4, 8000); OK(P.c.goal_steps == 8000); act(ACT_CFG, 0, 99); OK(P.b.cfg.quiet_from < 24); act(77, 1, 1); act(ACT_EXERCISE, 99, 5);
    uint32_t l0 = P.lease; to_board(MSG_TAKE, NULL, 0); pump(); OK(ph.has && P.where == PET_LENT && P.lease == l0 + 1);
    uint8_t on = 1; to_board(MSG_WAND, &on, 1); pet_aim(&P, 0.5f, -0.5f); pump(); OK(ph.aims == 1);
    act(ACT_STEPS, 100, 0); OK(ck_day_steps(&P.c, P.c.today) == 500); /* 猫不在家，板子不处理 */
    /* 手机里玩了一会儿，备份，再还回来 */
    P.ms += 600000; phone_live(pet_now(&P)); brain_steps(&ph.s.b, &ph.s.c, 700); sendcat(MSG_BACKUP); OK(ck_day_steps(&P.c, P.c.today) == 1200 && P.where == PET_LENT);
    brain_steps(&ph.s.b, &ph.s.c, 100); save_t old = ph.s; uint32_t ol = ph.lease; sendcat(MSG_GIVE); OK(P.where == PET_HOME && !ph.has && ck_day_steps(&P.c, P.c.today) == 1300); pet_aim(&P, 0, 0); pump(); OK(ph.aims == 1);
    act(ACT_STEPS, 50, 0); ph.s = old, ph.lease = ol; sendcat(MSG_GIVE); sendcat(MSG_BACKUP); OK(ck_day_steps(&P.c, P.c.today) == 1350); /* 旧编号重放无效 */
    /* 断线两分钟：用备份回家；旧手机再来也不认 */
    to_board(MSG_TAKE, NULL, 0); pump(); OK(ph.has); brain_steps(&ph.s.b, &ph.s.c, 50); sendcat(MSG_BACKUP); pet_link_down(&P);
    wait(100000); OK(P.where == PET_LENT); wait(30000); OK(P.where == PET_HOME && ck_day_steps(&P.c, P.c.today) == 1400);
    pet_link_up(&P, 185); hello(pet_now(&P)); OK(ph.trusted && !ph.has); sendcat(MSG_GIVE); OK(P.where == PET_HOME);
    /* 短暂断线：重连后猫还在手机里 */
    to_board(MSG_TAKE, NULL, 0); pump(); pet_link_down(&P); wait(20000); pet_link_up(&P, 185); hello(pet_now(&P)); OK(ph.has && P.where == PET_LENT);
    pet_shake(&P); pump(); OK(ph.come == 1 && P.where == PET_LENT); sendcat(MSG_GIVE); OK(P.where == PET_HOME);
    to_board(MSG_TAKE, NULL, 0); pump(); pet_shake(&P); wait(13000); OK(P.where == PET_HOME && !ph.has); /* 手机不理会 */
    /* 手机没确认收到 */
    auto_take = false; to_board(MSG_TAKE, NULL, 0); pump(); OK(P.pending); uint32_t l1 = P.lease; wait(6000); OK(!P.pending && P.where == PET_HOME);
    uint8_t g[4]; fput(g, l1); to_board(MSG_GOT, g, 4); OK(P.where == PET_HOME); auto_take = true;
    /* 连着却没动静：三分钟后回家；一直有备份就不回 */
    to_board(MSG_TAKE, NULL, 0); pump(); for (int i = 0; i < 9; i++) { wait(60000); phone_live(pet_now(&P)); sendcat(MSG_BACKUP); } OK(P.where == PET_LENT); wait(170000); OK(P.where == PET_LENT); wait(20000); OK(P.where == PET_HOME && !ph.has);
    /* 坏数据 */
    to_board(MSG_TAKE, NULL, 0); pump(); save_t good = ph.s; ph.s.b.energy = NAN; sendcat(MSG_GIVE); OK(P.where == PET_LENT); ph.s = good; ph.s.b.now += 9999; sendcat(MSG_GIVE); OK(P.where == PET_LENT); ph.s = good; sendcat(MSG_GIVE); OK(P.where == PET_HOME);
    uint32_t bad[PET_LOOK]; memcpy(bad, LOOK, sizeof bad); bad[8] = 99; to_board(MSG_LOOK, (uint8_t *)bad, sizeof bad); OK(!P.look_new); bad[8] = 0, bad[0] = 0x123456; to_board(MSG_LOOK, (uint8_t *)bad, sizeof bad); OK(P.look_new && P.look[0] == 0x123456);
    /* 存盘、读盘 */
    pet_save_t d; pet_store(&P, &d); pet_t old2 = P; pet_init(&P, LOOK, send, NULL); OK(pet_load(&P, &d) && P.lease == old2.lease && P.nkeys == 1 && !memcmp(&P.c, &old2.c, sizeof P.c)); d.lease ^= 1; OK(!pet_load(&P, &d));
    for (int i = 0; i < 6; i++) { pet_link_up(&P, 185); key[0] = (uint8_t)(100 + i); hello(T0); pet_confirm(&P); pump(); OK(ph.trusted); } OK(P.nkeys == PET_KEYS);
}
/* 步数只增不减：每次在"猫真正所在的一边"走路，任何时候都不该有两边同时拥有 */
static void chaos(int seed)
{
    srand((unsigned)seed); born(); pet_link_up(&P, 20 + rand() % 230); hello(T0); pet_confirm(&P); pump();
    long lost_max = 0; uint32_t seen = 0;
    for (int i = 0; i < 400; i++) {
        drop = rand() % 3 ? 0 : 15;
        switch (rand() % 11) {
        case 0: if (P.linked && !ph.has) to_board(MSG_TAKE, NULL, 0); break;
        case 1: if (P.linked && ph.has) sendcat(MSG_GIVE); break;
        case 2: case 3: if (P.linked && ph.has) sendcat(MSG_BACKUP); break;
        case 4: if (P.linked) pet_link_down(&P), qn = 0; break;
        case 5: case 6: if (!P.linked) { pet_link_up(&P, 20 + rand() % 230); drop = 0; hello(pet_now(&P)); } break;
        case 7: { pet_save_t d; pet_store(&P, &d); int64_t t = pet_now(&P); pet_link_down(&P); pet_init(&P, LOOK, send, NULL); OK(pet_load(&P, &d)); pet_set_time(&P, t); qn = 0; break; } /* 板子重启 */
        case 8: pet_shake(&P); break;
        case 9: if (P.linked && P.where == PET_HOME) act(ACT_STEPS, 10, 0); break;
        default: if (P.linked) { uint8_t j[40]; for (int k = 0; k < 40; k++) j[k] = (uint8_t)rand(); pet_rx(&P, j, 1 + rand() % 40); } break;
        }
        pump(); wait(rand() % 20000); if (ph.has) phone_live(pet_now(&P));
        drop = 0; if (P.linked && P.trusted) { uint8_t d[25] = {PET_PROTO}; int64_t t = pet_now(&P); memcpy(d + 1, key, 16), memcpy(d + 17, &t, 8); to_board(MSG_HELLO, d, 25); pump();
            OK(!(ph.has && P.where == PET_HOME)); } /* 通上话以后，绝不会两边都有 */
        save_t s; save_pack(&s, &P.b, &P.c, &P.g); OK(save_ok(&s)); OK(P.where != PET_EMPTY);
        uint32_t st = ck_day_steps(&P.c, P.c.today); if (P.c.today == (int32_t)(T0 / 86400)) { if (st < seen && seen - st > lost_max) lost_max = seen - st; seen = st > seen ? st : seen; }
    }
    OK(lost_max == 0); /* 板子记过的步数不会倒退 */
}
static float aimx, aimy;
static void turn(aim_t *a, float yaw, float pitch, float roll, float secs, float bias)
{
    /* 从真实姿态反推传感器读数：竖直方向在板子坐标里 = 先俯仰后翻滚 */
    static float cy, cp, cr; int n = (int)(secs * 100); float y0 = cy, p0 = cp, r0 = cr; if (secs == 0) { cy = yaw, cp = pitch, cr = roll; return; }
    for (int i = 1; i <= n; i++) {
        float up[2][3], ang[2][3];
        for (int k = 0; k < 2; k++) { float f = (float)(i - 1 + k) / n; ang[k][0] = y0 + (yaw - y0) * f, ang[k][1] = (p0 + (pitch - p0) * f) * 0.0174533f, ang[k][2] = (r0 + (roll - r0) * f) * 0.0174533f;
            float cq = cosf(ang[k][1]), sq = sinf(ang[k][1]); up[k][0] = -sinf(ang[k][2]) * cq, up[k][1] = sq, up[k][2] = cosf(ang[k][2]) * cq; }
        float dy = -(ang[1][0] - ang[0][0]) * 100, dp = (ang[1][1] - ang[0][1]) * 100 * 57.29578f, dr = (ang[1][2] - ang[0][2]) * 100 * 57.29578f, c = cosf(ang[1][2]), s = sinf(ang[1][2]);
        float g[3] = {up[1][0] * dy + dp * c + bias, up[1][1] * dy + dr + bias, up[1][2] * dy + dp * s + bias}; /* 约定：右转为正 yaw，绕上方逆时针为负 */
        aim_update(a, up[1], g, 0.01f);
    }
    cy = yaw, cp = pitch, cr = roll, aimx = a->x, aimy = a->y;
}
static void aiming(void)
{
    aim_t a; aim_init(&a); turn(&a, 0, 10, 0, 0, 0); turn(&a, 0, 10, 0, 3, 1.5f); aim_center(&a); turn(&a, 0, 10, 0, 0.1f, 1.5f); OK(fabsf(aimx) < 0.05f && fabsf(aimy) < 0.05f);
    turn(&a, 14, 10, 0, 0.3f, 1.5f); OK(fabsf(aimx - 0.5f) < 0.08f); turn(&a, -14, 10, 0, 0.4f, 1.5f); OK(fabsf(aimx + 0.5f) < 0.1f);
    turn(&a, 0, 10, 0, 0.3f, 1.5f); turn(&a, 0, 20, 0, 0.3f, 1.5f); OK(fabsf(aimy + 0.5f) < 0.1f); /* 抬高 = 往上 */
    turn(&a, 0, 10, 0, 0.3f, 1.5f); turn(&a, 0, 10, 40, 0.5f, 1.5f); aim_center(&a); turn(&a, 0, 10, 40, 0.1f, 1.5f); turn(&a, 14, 10, 40, 0.3f, 1.5f); OK(fabsf(aimx - 0.5f) < 0.1f); /* 手腕歪着也一样 */
    turn(&a, 200, 10, 40, 2, 1.5f); OK(aimx <= 1); turn(&a, 186, 10, 40, 0.3f, 1.5f); OK(fabsf(aimx - 0.5f) < 0.1f); /* 甩过头，往回就能动 */
    turn(&a, 186, 10, 40, 60, 1.5f); OK(fabsf(aimx - 0.5f) < 0.15f); /* 停一分钟基本不漂 */
}
int main(void)
{
    basics(); drop = 0; for (int s = 1; s <= 400; s++) chaos(s); aiming();
    printf("%ld checks, %ld failed, 存档 %d 字节\n", checks, fails, (int)sizeof(save_t));
    return fails != 0;
}
