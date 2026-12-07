//
// Created by Administrator on 2026/11/25.
//
#include "cmsis_os2.h"
#include "FreeRTOS.h"

#include "usart.h"
#include "LEDTypes.h"

void StartCommandTask(void *argument)
{
    UART7_Receive_Start();

    uint8_t receive;
    uint8_t command[50];
    uint8_t commandIndex = 0;

    for (;;)
    {
        osMessageQueueGet(CommandQueueHandle, &receive, 0, osWaitForever);  /* ← 改队列 */

        if (receive == '@')
        {
            commandIndex = 0;                     /* 包头: 重新开始 */
        }
        else if (receive == '\n')
        {
            command[commandIndex] = '\0';


            if (commandIndex > 0)
            {
                /* 这里就是一条完整命令, 长度 = commandIndex */
                if (commandIndex == 1) {
                    Motor_state = (uint8_t)(command[0]-'0');
                    LEDMessage *message = pvPortMalloc(sizeof(LEDMessage));

                    if (message != NULL) {
                        message->state = (LEDState)Motor_state;
                        osMessageQueuePut(LEDQueueHandle, &message, 0, 0);

                    }
                }

                HAL_UART_Transmit(&huart7, command, commandIndex, 100);
                HAL_UART_Transmit(&huart7, (uint8_t*)"\n",1, 100);
            }
            commandIndex = 0;
        }
        else if (receive != '\r')
        {
            if (commandIndex < sizeof(command) - 1) {
                command[commandIndex++] = receive;
            }
            else {
                commandIndex = 0;                 /* 超长丢弃, 等下一个 '@' */
            }
        }
    }
}

