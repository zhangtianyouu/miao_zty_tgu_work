#include "dbus.h"
#include "uart_bsp.h"
#include <string.h>



static Dbus_Data s_data;

/* DBUS 通道对应（DJI DR16 默认）
 *   ch0 = 右摇杆 左右
 *   ch1 = 右摇杆 上下
 *   ch2 = 左摇杆 左右
 *   ch3 = 左摇杆 上下
 * 通道数值范围 364 ~ 1684，中位 1024
 * s1 / s2 为拨杆，取值 1 / 2 / 3
 * DBUS 帧没有帧头字节, 字节 0~1 直接就是 ch0
 */
static void dbus_parse(const uint8_t *b, Dbus_Data *d)
{
    d->ch0 = (uint16_t)(((uint16_t)b[0] | ((uint16_t)b[1] << 8)) & 0x07FFU);
    d->ch1 = (uint16_t)((((uint16_t)b[1] >> 3) | ((uint16_t)b[2] << 5)) & 0x07FFU);
    d->ch2 = (uint16_t)((((uint16_t)b[2] >> 6) | ((uint16_t)b[3] << 2) |
                         ((uint16_t)b[4] << 10)) & 0x07FFU);
    d->ch3 = (uint16_t)((((uint16_t)b[4] >> 1) | ((uint16_t)b[5] << 7)) & 0x07FFU);

    d->s1 = (uint8_t)((b[5] >> 4) & 0x03U);
    d->s2 = (uint8_t)((b[5] >> 6) & 0x03U);

    d->mouse_x = (int16_t)((uint16_t)b[6]  | ((uint16_t)b[7]  << 8));
    d->mouse_y = (int16_t)((uint16_t)b[8]  | ((uint16_t)b[9]  << 8));
    d->mouse_z = (int16_t)((uint16_t)b[10] | ((uint16_t)b[11] << 8));
    d->mouse_left  = b[12];
    d->mouse_right = b[13];
    d->key = (uint16_t)((uint16_t)b[14] | ((uint16_t)b[15] << 8));
}



/* uart_bsp 的接收回调（中断上下文） */
static void dbus_on_frame(uint8_t *data, uint16_t size)
{
    if (size != DBUS_FRAME_SIZE)
    {
        return;
    }

    dbus_parse(data, &s_data);
    s_data.timestamp = HAL_GetTick();


}

void Dbus_Init(UART_HandleTypeDef *huart)
{
    memset(&s_data, 0, sizeof(s_data));
    /* 没收到数据时通道先取中位, 避免 0 映射成满速 */
    s_data.ch0 = 1024U;
    s_data.ch1 = 1024U;
    s_data.ch2 = 1024U;
    s_data.ch3 = 1024U;

    (void)UART_BSP_Init(huart, dbus_on_frame,MODE_DMA);
}

Dbus_Data *Dbus_GetData(void)
{
    return &s_data;
}
