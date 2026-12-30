#include "cmsis_os2.h"
#include "motor_dji.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "LEDTypes.h"
#include "dbus.h"

#define SPEED_MAX 10.0f        /* 先用低速测试 */

extern Motor_DJI motor_gm;

void StartMotorTask(void *argument)
{
    Dbus_Data *rc = Dbus_GetData();
    LEDState last_led = LED_STATE_FAULT;

    (void)argument;

    for (;;)
    {
        uint8_t enable = 0U;

        /* 三个条件同时满足才使能 */
        if ((HAL_GetTick() - rc->timestamp <= 100U) &&
            (motor_gm.status == MOTOR_DJI_STATUS_ONLINE) &&
            (rc->s2 == RC_SWITCH_DOWN))
        {
            enable = 1U;
        }

        if (enable)
        {

            float speed = ((float)rc->ch0 - 1024.0f) / 660.0f * SPEED_MAX;
            Motor_DJI_Set_Target_Omega(&motor_gm, speed);
        }
        else
        {

            Motor_DJI_Set_Target_Omega(&motor_gm, 0.0f);
        }

        /* LED 状态：使能 -> 彩虹，禁止 -> 红蓝闪 */
        LEDState want = enable ? LED_STATE_TRUE : LED_STATE_FAULT;

        if (want != last_led)
        {
            last_led = want;

            LEDMessage *message = pvPortMalloc(sizeof(LEDMessage));
            if (message != NULL)
            {
                message->state = want;
                osMessageQueuePut(LEDQueueHandle, &message, 0, 0);
            }
        }

        osDelay(10);
    }
}
