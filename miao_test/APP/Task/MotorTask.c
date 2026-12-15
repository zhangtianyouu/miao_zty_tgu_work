#include "cmsis_os2.h"

#include "motor_dji.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "LEDTypes.h"

/* main.c 里定义的那个电机对象 */
extern Motor_DJI motor_gm;

void StartMotorTask(void *argument)
{
    char msg[100];

    for (;;)
    {
        if (motor_gm.status == MOTOR_DJI_STATUS_OFFLINE){
            Motor_state = 0;
        }
        Motor_DJI_Set_Target_Omega(&motor_gm, (Motor_state == 1) ? 20.0f : 0.0f);


        // int len = sprintf(msg, "%.3f,%.3f\n",
        //                   motor_gm.feedback.omega,
        //                   motor_gm.feedback.torque);
        // HAL_UART_Transmit(&huart7, (uint8_t *)msg, (uint16_t)len, 100);

        osDelay(10);
    }
}
