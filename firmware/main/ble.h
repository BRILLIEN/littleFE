/* 蓝牙低功耗：只管把一帧帧字节送到和收下，内容由 core/pet.c 处理 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef enum { BLE_UP, BLE_DOWN, BLE_MTU, BLE_DATA } ble_kind_t;
typedef struct { uint8_t kind, len; uint8_t d[244]; } ble_event_t; /* UP、MTU：d[0] 是一帧最多几个字节 */
bool ble_start(void);
bool ble_poll(ble_event_t *e);               /* 在主循环里取，没有就返回 false */
void ble_send(void *ctx, const uint8_t *frame, int n);
