#include "BMI088Middleware.h"
#include "main.h"

#define BMI088_USING_SPI_UNIT   hspi2

extern SPI_HandleTypeDef BMI088_USING_SPI_UNIT;

/* CS 引脚: 按 DM-MC02 管脚标注图
 *   加速度计 CS = PC0
 *   陀螺仪   CS = PC3
 * 如果 Cubemx 里给引脚起了别的 Label, 改这里即可 */
#define ACC_CS_GPIO_Port    GPIOC
#define ACC_CS_Pin          GPIO_PIN_0
#define GYRO_CS_GPIO_Port   GPIOC
#define GYRO_CS_Pin         GPIO_PIN_3

void BMI088_GPIO_init(void)
{
}

void BMI088_com_init(void)
{
}

void BMI088_delay_ms(uint16_t ms)
{
    HAL_Delay(ms);
}

/* 粗略微秒延时: 不依赖 SysTick (本工程 SysTick 归 FreeRTOS 用) */
void BMI088_delay_us(uint16_t us)
{
    uint32_t count = (uint32_t)us * 120U;   /* 240MHz 下约 1us ≈ 120 次循环 */

    while (count--)
    {
        __NOP();
    }
}

void BMI088_ACCEL_NS_L(void)
{
    HAL_GPIO_WritePin(ACC_CS_GPIO_Port, ACC_CS_Pin, GPIO_PIN_RESET);
}

void BMI088_ACCEL_NS_H(void)
{
    HAL_GPIO_WritePin(ACC_CS_GPIO_Port, ACC_CS_Pin, GPIO_PIN_SET);
}

void BMI088_GYRO_NS_L(void)
{
    HAL_GPIO_WritePin(GYRO_CS_GPIO_Port, GYRO_CS_Pin, GPIO_PIN_RESET);
}

void BMI088_GYRO_NS_H(void)
{
    HAL_GPIO_WritePin(GYRO_CS_GPIO_Port, GYRO_CS_Pin, GPIO_PIN_SET);
}

uint8_t BMI088_read_write_byte(uint8_t txdata)
{
    uint8_t rx_data;
    HAL_SPI_TransmitReceive(&BMI088_USING_SPI_UNIT, &txdata, &rx_data, 1, 1000);
    return rx_data;
}
