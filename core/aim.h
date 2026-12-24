/* 把板子的转动换成逗猫棒的位置，像体感遥控器：板子顶边指向屏幕。
   上下用重力算，不会漂；左右只能靠陀螺仪累加，时间长了会偏，所以留了对准。 */
#pragma once
#include <stdbool.h>
typedef struct {
    float up[3], bias[3]; /* 上方在板子坐标里的方向；陀螺仪零偏 */
    float yaw, pitch0, still;
    bool ready, center;
    float x, y;           /* 结果，-1..1，右和下为正 */
} aim_t;
void aim_init(aim_t *a);
void aim_center(aim_t *a);
/* acc: g，gyr: 度/秒，板子坐标：x 向右，y 向顶边，z 朝屏幕外 */
void aim_update(aim_t *a, const float acc[3], const float gyr[3], float dt);
