/* 微雪 ESP32-S3-Touch-AMOLED-1.75C 的屏幕、触摸、传感器、电源和声音。
   任何一个部件没有响应都不会让程序停下，只是对应的功能不可用。
   引脚和初始化命令取自微雪官方的板级支持包。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define LCD_W 466

bool board_i2c(void);
int  board_i2c_found(uint8_t addr);          /* 这个地址有没有芯片应答 */

bool lcd_init(void);
void lcd_bright(int percent);
/* 把 fb 里的一块送上屏幕，x1、y1 不含；fb 是本机字节序的 RGB565 */
void lcd_push(const uint16_t *fb, int x0, int y0, int x1, int y1);

bool touch_init(void);
bool touch_read(int *x, int *y);             /* 正在按着返回 true */

bool imu_init(void);
bool imu_read(float acc[3], float gyr[3]);   /* g 和 度/秒，芯片自己的方向 */

/* 时钟芯片：存的是本地时间，从 1970 年起的秒数。没设过或停过电返回 0 */
int64_t clock_read(void);
bool clock_write(int64_t local);

typedef struct { int pct, mv; bool present, charging, usb; } power_t; /* pct、mv 读不到时为 -1 */
bool power_init(void);
bool power_read(power_t *p);

/* 放一声短音并同时录音。quiet、loud 是放音前后麦克风听到的响度 */
bool sound_test(float *quiet, float *loud);
