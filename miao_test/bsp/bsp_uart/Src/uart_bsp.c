#include "uart_bsp.h"
#include "cmsis_os2.h"
#include <string.h>

typedef struct
{
    UART_HandleTypeDef *huart;
    uint8_t             rx_buf[UART_BSP_RX_BUF_SIZE];
    UART_BSP_RxCallback rx_cb;
    osMutexId_t         tx_mutex;   /* 发送互斥：同一时刻只允许一个发送 */
    osSemaphoreId_t     tx_done;    /* 发送完成信号：HAL 的 TxCplt 回调里释放 */
    Mode                mode;       /* 接收模式 */
} UartBspSlot;

static UartBspSlot s_slots[UART_BSP_MAX_INSTANCES];
static uint8_t     s_count = 0U;

static UartBspSlot *slot_find(UART_HandleTypeDef *huart)
{
    for (uint8_t i = 0U; i < s_count; i++)
    {
        if (s_slots[i].huart == huart)
        {
            return &s_slots[i];
        }
    }
    return NULL;
}

/* ---------------- 接收 ---------------- */

static void rx_start(UartBspSlot *s)
{
    if (s->rx_cb == NULL)
    {
        return;
    }

    if (s->mode == MODE_DMA)
    {
        if (s->huart->hdmarx == NULL)
        {
            return;
        }
        HAL_UARTEx_ReceiveToIdle_DMA(s->huart, s->rx_buf, UART_BSP_RX_BUF_SIZE);
        __HAL_DMA_DISABLE_IT(s->huart->hdmarx, DMA_IT_HT);
    }
    else if(s->mode == MODE_IT)
    {
        HAL_UARTEx_ReceiveToIdle_IT(s->huart, s->rx_buf, UART_BSP_RX_BUF_SIZE);
    }


}

uint8_t UART_BSP_Init(UART_HandleTypeDef *huart, UART_BSP_RxCallback rx_cb, Mode mode)
{
    if (huart == NULL)
    {
        return 1U;
    }

    UartBspSlot *s = slot_find(huart);
    if (s == NULL)
    {
        if (s_count >= UART_BSP_MAX_INSTANCES)
        {
            return 2U;
        }
        s = &s_slots[s_count++];
        memset(s, 0, sizeof(*s));
        s->huart    = huart;
        s->tx_mutex = osMutexNew(NULL);
        s->tx_done  = osSemaphoreNew(1U, 0U, NULL);
    }

    s->mode  = mode;
    s->rx_cb = rx_cb;

    if (rx_cb != NULL)
    {
        rx_start(s);
    }

    return 0U;
}

void UART_BSP_RxEvent(UART_HandleTypeDef *huart, uint16_t size)
{
    UartBspSlot *s = slot_find(huart);
    if (s == NULL)
    {
        return;
    }

    if (size > UART_BSP_RX_BUF_SIZE)
    {
        size = UART_BSP_RX_BUF_SIZE;
    }

    if ((size > 0U) && (s->rx_cb != NULL))
    {
        s->rx_cb(s->rx_buf, size);
    }

    rx_start(s);   /* 重新武装 */
}

void UART_BSP_Error(UART_HandleTypeDef *huart)
{
    UartBspSlot *s = slot_find(huart);
    if (s == NULL)
    {
        return;
    }

    /* 如果发送正在等完成信号，先把它唤醒，避免卡死 */
    if (s->tx_done != NULL)
    {
        (void)osSemaphoreRelease(s->tx_done);
    }

    rx_start(s);
}

/* ---------------- 发送 ---------------- */

HAL_StatusTypeDef UART_BSP_Send(UART_HandleTypeDef *huart,
                                const uint8_t *data, uint16_t len)
{
    if ((huart == NULL) || (data == NULL) || (len == 0U))
    {
        return HAL_ERROR;
    }

    UartBspSlot *s = slot_find(huart);
    osMutexId_t mtx = (s != NULL) ? s->tx_mutex : NULL;
    uint8_t locked = 0U;

    if ((mtx != NULL) && (osKernelGetState() == osKernelRunning))
    {
        if (osMutexAcquire(mtx, osWaitForever) == osOK)
        {
            locked = 1U;
        }
    }

    HAL_StatusTypeDef st = HAL_UART_Transmit(huart, (uint8_t *)data, len, 100U);

    if (locked)
    {
        (void)osMutexRelease(mtx);
    }

    return st;
}

HAL_StatusTypeDef UART_BSP_SendString(UART_HandleTypeDef *huart, const char *str)
{
    if (str == NULL)
    {
        return HAL_ERROR;
    }
    return UART_BSP_Send(huart, (const uint8_t *)str, (uint16_t)strlen(str));
}

/* dma=0 用中断发送，dma=1 用 DMA 发送；两者都等发送完成才返回 */
static HAL_StatusTypeDef uart_bsp_send_async(UART_HandleTypeDef *huart,
                                             const uint8_t *data, uint16_t len,
                                             uint8_t dma)
{
    if ((huart == NULL) || (data == NULL) || (len == 0U))
    {
        return HAL_ERROR;
    }

    UartBspSlot *s = slot_find(huart);
    if (s == NULL)
    {
        return HAL_ERROR;
    }

    if (dma && (huart->hdmatx == NULL))
    {
        return HAL_ERROR;   /* 没配 TX DMA */
    }

    /* 调度器还没启动：信号量不能用, 退回阻塞发送 */
    if (osKernelGetState() != osKernelRunning)
    {
        return HAL_UART_Transmit(huart, (uint8_t *)data, len, 100U);
    }

    osMutexId_t mtx = s->tx_mutex;
    uint8_t locked = 0U;

    if ((mtx != NULL) && (osMutexAcquire(mtx, osWaitForever) == osOK))
    {
        locked = 1U;
    }

    (void)osSemaphoreAcquire(s->tx_done, 0U);   /* 清掉残留的完成信号 */

    HAL_StatusTypeDef st;
    if (dma)
    {
        st = HAL_UART_Transmit_DMA(huart, (uint8_t *)data, len);
    }
    else
    {
        st = HAL_UART_Transmit_IT(huart, (uint8_t *)data, len);
    }

    if (st == HAL_OK)
    {
        if (osSemaphoreAcquire(s->tx_done, 1000U) != osOK)
        {
            st = HAL_TIMEOUT;
        }
        else if (huart->ErrorCode != HAL_UART_ERROR_NONE)
        {
            st = HAL_ERROR;
        }
    }

    if (locked)
    {
        (void)osMutexRelease(mtx);
    }

    return st;
}

HAL_StatusTypeDef UART_BSP_Send_IT(UART_HandleTypeDef *huart,
                                   const uint8_t *data, uint16_t len)
{
    return uart_bsp_send_async(huart, data, len, 0U);
}

HAL_StatusTypeDef UART_BSP_Send_DMA(UART_HandleTypeDef *huart,
                                    const uint8_t *data, uint16_t len)
{
    return uart_bsp_send_async(huart, data, len, 1U);
}

void UART_BSP_TxCplt(UART_HandleTypeDef *huart)
{
    UartBspSlot *s = slot_find(huart);
    if ((s != NULL) && (s->tx_done != NULL))
    {
        (void)osSemaphoreRelease(s->tx_done);
    }
}
