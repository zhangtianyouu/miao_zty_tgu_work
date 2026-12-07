//
// Created by Administrator on 2026/11/25.
//

#ifndef SECOND_LEDTYPES_H
#define SECOND_LEDTYPES_H
#include <stdint.h>


typedef enum {
    LED_STATE_TRUE = 1,
    LED_STATE_FAULT = 0
}LEDState;

typedef struct {
    LEDState state;
}LEDMessage;
















#endif //SECOND_LEDTYPES_H
