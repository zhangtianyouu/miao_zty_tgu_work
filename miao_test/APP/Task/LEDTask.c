#include "cmsis_os2.h"
#include "ws2812.h"
#include "FreeRTOS.h"
#include "LEDTypes.h"
#include "main.h"
//
// Created by Administrator on 2026/11/24.
//
void StartLEDTask(void *argument) {
    LEDMessage *message;


    LEDState   state = LED_STATE_FAULT;  //默认

    for (;;)
    {

        if (osMessageQueueGet(LEDQueueHandle, &message, 0, 0) == osOK) {
           state = message->state;
            vPortFree(message);
        }
        //红->绿
        switch (state) {
            case LED_STATE_TRUE:
                for (int i=0; i<=255; i++) {
                WS2812_Ctrl(255-i,i,0);
                osDelay(2);
                }
            //绿->蓝
                for (int i=0; i<=255; i++) {
                WS2812_Ctrl(0,255-i,i);
                osDelay(2);
                }
            //蓝->红
                for (int i=0; i<=255; i++) {
                WS2812_Ctrl(i,0,255-i);
                osDelay(2);
                }
                break;
            case LED_STATE_FAULT:
                for (int i=0; i<=1; i++) {
                    WS2812_Ctrl(255,0,0);
                    osDelay(600);
                    WS2812_Ctrl(0,0,255);
                    osDelay(600);
                }
                break;
        }


    }
}