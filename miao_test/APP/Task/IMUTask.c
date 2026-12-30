#include <stdio.h>
#include <string.h>

#include "BMI088driver.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "ins.h"
#include "main.h"
#include "motor_dji.h"
#include "usart.h"
#include "uart_bsp.h"
//
// Created by Administrator on 2026/12/15.
//
char buff[256];
extern Motor_DJI motor_gm;
void StartIMUTask(void *argument)
{


    (void)argument;
                        /* 只调一次, 内部会阻塞约 0.7s */
    ins_data_t *ins = ins_data();



    for (;;)
    {
        ins_update();




        // 通过串口2把数据发给vofa（使用FireWater数据引擎）
        sprintf(buff, "%.3f,%.3f,%.3f, %.3f, %.3f, %.2f, %.2f, %.2f, %.3f, %.3f, %.3f\n",
        motor_gm.feedback.omega,motor_gm.feedback.torque,ins->gyro[0], ins->gyro[1], ins->gyro[2],
                  ins->gyro_accel[0], ins->gyro_accel[1], ins->gyro_accel[2],
                  ins->roll, ins->pitch, ins->yaw);
        UART_BSP_SendString(&huart7, buff);

        osDelay(10);
    }
}