#ifndef DBUS_H
#define DBUS_H

#include "main.h"
#include <stdint.h>

#define DBUS_FRAME_SIZE   18U

#define RC_SWITCH_UP     1
#define RC_SWITCH_DOWN   2
#define RC_SWITCH_MIDDLE 3


/* 通道值范围 364 ~ 1684, 中位 1024 */
typedef struct
{
    uint16_t ch0, ch1, ch2, ch3;
    uint8_t  s1, s2;
    int16_t  mouse_x, mouse_y, mouse_z;
    uint8_t  mouse_left, mouse_right;
    uint16_t key;
    uint32_t timestamp;      /* 最近一次更新时间, ms */
} Dbus_Data;

void Dbus_Init(UART_HandleTypeDef *huart);
Dbus_Data *Dbus_GetData(void);

#endif
