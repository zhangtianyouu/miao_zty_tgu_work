#include <stdio.h>
#include <string.h>

#include "BMI088driver.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "ins.h"
#include "main.h"
#include "motor_dji.h"
#include "usart.h"
//
// Created by Administrator on 2026/12/15.
//
char buff[256];
extern Motor_DJI motor_gm;
void StartIMUTask(void *argument)
{


    (void)argument;
    ins_init();                     /* 只调一次, 内部会阻塞约 0.7s */
    ins_data_t *ins = ins_data();
    /* 初始化一次, 失败就等 100ms 重试 */


    for (;;)
    {
        ins_update();




        // 通过串口2把数据发给vofa（使用FireWater数据引擎）
        sprintf(buff, "%.3f,%.3f,%.3f, %.3f, %.3f, %.2f, %.2f, %.2f, %.3f, %.3f, %.3f\n",
        motor_gm.feedback.omega,motor_gm.feedback.torque,ins->gyro[0], ins->gyro[1], ins->gyro[2],
                  ins->gyro_accel[0], ins->gyro_accel[1], ins->gyro_accel[2],
                  ins->roll, ins->pitch, ins->yaw);
        HAL_UART_Transmit(&huart7, (uint8_t *)buff, strlen(buff),100);

        osDelay(10);
    }
}