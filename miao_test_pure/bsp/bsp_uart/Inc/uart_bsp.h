#ifndef UART_BSP_H
#define UART_BSP_H

#include "main.h"
#include <stdint.h>

/* 最多注册几路串口 */
#ifndef UART_BSP_MAX_INSTANCES
#define UART_BSP_MAX_INSTANCES   5U
#endif

/* 每路串口的接收缓冲区大小 */
#ifndef UART_BSP_RX_BUF_SIZE
#define UART_BSP_RX_BUF_SIZE     128U
#endif

/* 接收模式（只用于 Init；发送请用对应的 Send / Send_IT / Send_DMA） */
typedef enum {
    MODE_DMA = 0,
    MODE_IT,
} Mode;

/*
 * 接收回调（中断上下文）：
 *   data 指向内部缓冲区，回调返回后会被下一帧覆盖
 *
 */
typedef void (*UART_BSP_RxCallback)(uint8_t *data, uint16_t size);

/* 注册串口；rx_cb==NULL 时只注册发送互斥（不启动接收） */
uint8_t UART_BSP_Init(UART_HandleTypeDef *huart, UART_BSP_RxCallback rx_cb, Mode mode);

/* 阻塞发送（内部互斥，忙等） */
HAL_StatusTypeDef UART_BSP_Send(UART_HandleTypeDef *huart,
                                const uint8_t *data, uint16_t len);
HAL_StatusTypeDef UART_BSP_SendString(UART_HandleTypeDef *huart, const char *str);

/* 中断/DMA 发送：调用后立即启动，内部等发送完成才返回（等待时让出 CPU） */
HAL_StatusTypeDef UART_BSP_Send_IT(UART_HandleTypeDef *huart,
                                   const uint8_t *data, uint16_t len);
HAL_StatusTypeDef UART_BSP_Send_DMA(UART_HandleTypeDef *huart,
                                    const uint8_t *data, uint16_t len);

/* 给 HAL 全局回调转发用 */
void UART_BSP_RxEvent(UART_HandleTypeDef *huart, uint16_t size);
void UART_BSP_Error(UART_HandleTypeDef *huart);
void UART_BSP_TxCplt(UART_HandleTypeDef *huart);

#endif
