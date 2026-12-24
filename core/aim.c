#include "aim.h"
#include <math.h>
#define RAD 0.01745329f
#define SPAN_X 28.0f /* 左右各转这么多度，从屏幕中间到边上 */
#define SPAN_Y 20.0f
static float lim(float v, float r) { return v < -r ? -r : v > r ? r : v; }

void aim_init(aim_t *a) { *a = (aim_t){.center = true}; }
void aim_center(aim_t *a) { a->center = true; }
void aim_update(aim_t *a, const float acc[3], const float gyr[3], float dt)
{
    float len = sqrtf(acc[0] * acc[0] + acc[1] * acc[1] + acc[2] * acc[2]), w[3], spin = 0;
    if (!(len > 0.05f) || !(dt > 0) || dt > 0.2f) return;
    if (!a->ready) {
        for (int i = 0; i < 3; i++) a->up[i] = acc[i] / len;
        a->ready = true;
    }
    for (int i = 0; i < 3; i++) w[i] = gyr[i] - a->bias[i], spin += w[i] * w[i];
    /* 放着不动时，读数就是零偏，慢慢扣掉 */
    a->still = spin < 16 && fabsf(len - 1) < 0.06f ? a->still + dt : 0;
    if (a->still > 0.4f) for (int i = 0; i < 3; i++) a->bias[i] += w[i] * fminf(1, dt * 2);
    /* 板子转多少，"上方"就反着转多少；再用重力慢慢校正。甩得猛时重力不准，就少信它 */
    float *u = a->up, r[3] = {w[0] * RAD * dt, w[1] * RAD * dt, w[2] * RAD * dt};
    float d[3] = {u[1] * r[2] - u[2] * r[1], u[2] * r[0] - u[0] * r[2], u[0] * r[1] - u[1] * r[0]};
    float trust = fminf(1, dt * 3) * fmaxf(0, 1 - fabsf(len - 1) * 3), n = 0;
    for (int i = 0; i < 3; i++) u[i] += d[i] + (acc[i] / len - u[i]) * trust;
    for (int i = 0; i < 3; i++) n += u[i] * u[i];
    n = sqrtf(n) + 1e-6f;
    for (int i = 0; i < 3; i++) u[i] /= n;
    float pitch = asinf(lim(u[1], 1)) / RAD;
    if (a->center) a->center = false, a->yaw = 0, a->pitch0 = pitch;
    a->yaw = lim(a->yaw - (w[0] * u[0] + w[1] * u[1] + w[2] * u[2]) * dt, SPAN_X); /* 绕竖直轴逆时针是向左 */
    a->x = a->yaw / SPAN_X, a->y = lim((a->pitch0 - pitch) / SPAN_Y, 1);
}
