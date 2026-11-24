/**
 * @file motor_dji.c
 * @brief 大疆电机驱动（C 版）实现
 */

/* Includes ------------------------------------------------------------------*/

#include "motor_dji.h"
#include <string.h>

/* Private variables ---------------------------------------------------------*/

/* 注册表：Init 过的电机都挂在这里, RxDispatch 遍历它认领帧 */
static Motor_DJI *s_motor[MOTOR_DJI_MAX_COUNT];
static uint8_t s_motor_count = 0U;

/* Private function prototypes -----------------------------------------------*/

static uint8_t *motor_dji_tx_buffer(FDCAN_HandleTypeDef *bus, uint16_t tx_id);

static int16_t motor_dji_read_be_i16(const uint8_t *p);

static float motor_dji_constrain(float value, float limit);

static void motor_dji_rx(Motor_DJI *motor, const uint8_t *data);

static void motor_dji_calculate(Motor_DJI *motor);

static void motor_dji_output(Motor_DJI *motor);

/* Function prototypes -------------------------------------------------------*/

/**
 * @brief 取共享发送缓冲区指针
 * @note  0x200/0x1FE/0x1FF/0x2FE/0x2FF 都是 drv_can.c 里定义的全局数组
 */
static uint8_t *motor_dji_tx_buffer(FDCAN_HandleTypeDef *bus, uint16_t tx_id)
{
    static uint8_t *const table[3][5] =
    {
        { CAN1_0x200_Tx_Data, CAN1_0x1fe_Tx_Data, CAN1_0x1ff_Tx_Data, CAN1_0x2fe_Tx_Data, CAN1_0x2ff_Tx_Data },
        { CAN2_0x200_Tx_Data, CAN2_0x1fe_Tx_Data, CAN2_0x1ff_Tx_Data, CAN2_0x2fe_Tx_Data, CAN2_0x2ff_Tx_Data },
        { CAN3_0x200_Tx_Data, CAN3_0x1fe_Tx_Data, CAN3_0x1ff_Tx_Data, CAN3_0x2fe_Tx_Data, CAN3_0x2ff_Tx_Data },
    };

    uint8_t bus_index;
    uint8_t column;

    /* 用 Instance 判断总线, 这样即使 CubeMX 没生成 hfdcan2/hfdcan3 也能编译 */
    if (bus->Instance == FDCAN1)
    {
        bus_index = 0U;
    }
    else if (bus->Instance == FDCAN2)
    {
        bus_index = 1U;
    }
    else if (bus->Instance == FDCAN3)
    {
        bus_index = 2U;
    }
    else
    {
        return NULL;
    }

    switch (tx_id)
    {
    case 0x200U: column = 0U; break;
    case 0x1FEU: column = 1U; break;
    case 0x1FFU: column = 2U; break;
    case 0x2FEU: column = 3U; break;
    case 0x2FFU: column = 4U; break;
    default: return NULL;
    }

    return table[bus_index][column];
}

/**
 * @brief 大端 16 位读取（显式处理符号位, 不依赖实现定义行为）
 */
static int16_t motor_dji_read_be_i16(const uint8_t *p)
{
    int32_t value = ((int32_t)p[0] << 8) | (int32_t)p[1];

    if ((value & 0x8000) != 0)
    {
        value -= 0x10000;
    }

    return (int16_t)value;
}

static float motor_dji_constrain(float value, float limit)
{
    if (value > limit)
    {
        return limit;
    }

    if (value < -limit)
    {
        return -limit;
    }

    return value;
}

/**
 * @brief 初始化并注册一台电机
 */
uint8_t Motor_DJI_Init(Motor_DJI *motor, Motor_DJI_Type type, FDCAN_HandleTypeDef *bus, uint8_t id)
{
    uint8_t i;

    if ((motor == NULL) || (bus == NULL) || (id < 1U) || (id > 8U))
    {
        return 1U;
    }

    if (s_motor_count >= MOTOR_DJI_MAX_COUNT)
    {
        return 2U;
    }

    memset(motor, 0, sizeof(Motor_DJI));

    motor->type = type;
    motor->bus = bus;
    motor->id = id;

    switch (type)
    {
    case MOTOR_DJI_TYPE_GM6020:
        motor->gearbox = 1.0f;
        motor->torque_per_amp = 0.741f;
        motor->out_per_amp = 16384.0f / 3.0f;
        motor->out_max = 16384.0f;
        motor->rx_id = (uint16_t)(0x204U + id);
        motor->tx_id = (id <= 4U) ? 0x1FEU : 0x2FEU;
        break;

    case MOTOR_DJI_TYPE_C620:
        motor->gearbox = 3591.0f / 187.0f;
        motor->torque_per_amp = 0.3f;
        motor->out_per_amp = 16384.0f / 20.0f;
        motor->out_max = 16384.0f;
        motor->rx_id = (uint16_t)(0x200U + id);
        motor->tx_id = (id <= 4U) ? 0x200U : 0x1FFU;
        break;

    case MOTOR_DJI_TYPE_C610:
        motor->gearbox = 36.0f;
        motor->torque_per_amp = 0.18f;
        motor->out_per_amp = 10000.0f / 10.0f;
        motor->out_max = 10000.0f;
        motor->rx_id = (uint16_t)(0x200U + id);
        motor->tx_id = (id <= 4U) ? 0x200U : 0x1FFU;
        break;

    default:
        return 1U;
    }

    /* 同一总线同一反馈 ID 不允许重复注册 */
    for (i = 0U; i < s_motor_count; i++)
    {
        if ((s_motor[i]->bus == bus) && (s_motor[i]->rx_id == motor->rx_id))
        {
            return 3U;
        }
    }

    motor->tx_buf = motor_dji_tx_buffer(bus, motor->tx_id);
    if (motor->tx_buf == NULL)
    {
        return 1U;
    }

    motor->tx_offset = (uint8_t)(((id - 1U) & 0x03U) * 2U);

    motor->max_torque = motor->torque_per_amp * (motor->out_max / motor->out_per_amp) * motor->gearbox;

    motor->status = MOTOR_DJI_STATUS_OFFLINE;
    motor->method = MOTOR_DJI_CTRL_TORQUE;

    /* PID: 增益先全 0, 限幅必须设, 否则 PID_Compute 的输出永远是 0 */
    PID_Init(&motor->pid_angle, 0.0f, 0.0f, 0.0f, 0.0f, MOTOR_DJI_DT);
    PID_SetLimits(&motor->pid_angle, 5.0f, MOTOR_DJI_OMEGA_TARGET_MAX);

    PID_Init(&motor->pid_omega, 0.0f, 0.0f, 0.0f, 0.0f, MOTOR_DJI_DT);
    PID_SetLimits(&motor->pid_omega, motor->max_torque, motor->max_torque);

    s_motor[s_motor_count] = motor;
    s_motor_count++;

    motor->registered = 1U;

    return 0U;
}

/**
 * @brief 接收分发
 */
uint8_t Motor_DJI_RxDispatch(FDCAN_HandleTypeDef *bus, uint16_t std_id, uint8_t *data)
{
    uint8_t i;

    if (data == NULL)
    {
        return 0U;
    }

    for (i = 0U; i < s_motor_count; i++)
    {
        if ((s_motor[i]->bus == bus) && (s_motor[i]->rx_id == std_id))
        {
            motor_dji_rx(s_motor[i], data);
            return 1U;
        }
    }

    return 0U;
}

/**
 * @brief 解析一帧反馈：大端拆解 + 多圈累计 + 物理量换算
 */
static void motor_dji_rx(Motor_DJI *motor, const uint8_t *data)
{
    int16_t delta_encoder;
    uint16_t encoder;

    encoder = (uint16_t)(((uint16_t)data[0] << 8) | (uint16_t)data[1]);

    motor->feedback.encoder = encoder;
    motor->feedback.speed_rpm = motor_dji_read_be_i16(&data[2]);
    motor->feedback.current_raw = motor_dji_read_be_i16(&data[4]);
    motor->feedback.temperature = (float)data[6];

    /* 多圈累计：过零时判断是正转还是反转 */
    delta_encoder = (int16_t)(encoder - motor->feedback.pre_encoder);

    if (delta_encoder < -(int16_t)(MOTOR_DJI_ENCODER_PER_ROUND / 2.0f))
    {
        motor->feedback.total_round++;
    }
    else if (delta_encoder > (int16_t)(MOTOR_DJI_ENCODER_PER_ROUND / 2.0f))
    {
        motor->feedback.total_round--;
    }

    motor->feedback.pre_encoder = encoder;
    motor->feedback.total_encoder = motor->feedback.total_round * (int32_t)MOTOR_DJI_ENCODER_PER_ROUND + (int32_t)encoder;

    /* 物理量 */
    motor->feedback.angle = (float)motor->feedback.total_encoder / MOTOR_DJI_ENCODER_PER_ROUND
                            * 2.0f * 3.14159265358979323846f / motor->gearbox;
    motor->feedback.omega = (float)motor->feedback.speed_rpm * MOTOR_DJI_RPM_TO_RADPS / motor->gearbox;
    motor->feedback.torque = (float)motor->feedback.current_raw / motor->out_per_amp
                             * motor->torque_per_amp * motor->gearbox;

    motor->flag++;
    motor->status = MOTOR_DJI_STATUS_ONLINE;
}

/**
 * @brief 1 ms 周期：算 PID、写缓冲区、统一发帧
 */
void Motor_DJI_TIM_1ms_Callback(void)
{
    uint8_t i;
    uint8_t j;

    for (i = 0U; i < s_motor_count; i++)
    {
        motor_dji_calculate(s_motor[i]);
        motor_dji_output(s_motor[i]);
    }

    /* 同一个缓冲区只发一次（4 台电机共用一个帧） */
    for (i = 0U; i < s_motor_count; i++)
    {
        uint8_t sent = 0U;

        for (j = 0U; j < i; j++)
        {
            if (s_motor[j]->tx_buf == s_motor[i]->tx_buf)
            {
                sent = 1U;
                break;
            }
        }

        if (sent == 0U)
        {
            (void)CAN_Transmit_Data(s_motor[i]->bus, s_motor[i]->tx_id, s_motor[i]->tx_buf, 8U);
        }
    }
}

/**
 * @brief 100 ms 周期：失联检测
 */
void Motor_DJI_TIM_100ms_Alive_Callback(void)
{
    uint8_t i;

    for (i = 0U; i < s_motor_count; i++)
    {
        Motor_DJI *motor = s_motor[i];

        if (motor->flag == motor->pre_flag)
        {
            motor->status = MOTOR_DJI_STATUS_OFFLINE;
            PID_Reset(&motor->pid_angle);
            PID_Reset(&motor->pid_omega);
        }
        else
        {
            motor->status = MOTOR_DJI_STATUS_ONLINE;
        }

        motor->pre_flag = motor->flag;
    }
}

/**
 * @brief 计算一次控制输出
 */
static void motor_dji_calculate(Motor_DJI *motor)
{
    float omega_target;

    if (motor->status != MOTOR_DJI_STATUS_ONLINE)
    {
        motor->out = 0.0f;
        return;
    }

    switch (motor->method)
    {
    case MOTOR_DJI_CTRL_TORQUE:
        break;

    case MOTOR_DJI_CTRL_OMEGA:
        PID_SetTarget(&motor->pid_omega, motor->target_omega + motor->ff_omega);
        motor->target_torque = PID_Compute(&motor->pid_omega, motor->feedback.omega);
        break;

    case MOTOR_DJI_CTRL_ANGLE:
        PID_SetTarget(&motor->pid_angle, motor->target_angle);
        omega_target = PID_Compute(&motor->pid_angle, motor->feedback.angle);
        omega_target = motor_dji_constrain(omega_target, MOTOR_DJI_OMEGA_TARGET_MAX);

        PID_SetTarget(&motor->pid_omega, omega_target + motor->ff_omega);
        motor->target_torque = PID_Compute(&motor->pid_omega, motor->feedback.omega);
        break;

    default:
        motor->target_torque = 0.0f;
        break;
    }

    /* 力矩 → 电流刻度 */
    motor->out = (motor->target_torque + motor->ff_torque)
                 / motor->torque_per_amp / motor->gearbox * motor->out_per_amp;

    motor->out = motor_dji_constrain(motor->out, motor->out_max);
}

/**
 * @brief 把输出写进共享缓冲区（大端 2 字节）
 */
static void motor_dji_output(Motor_DJI *motor)
{
    int16_t raw = (int16_t)motor->out;
    uint16_t bits = (uint16_t)raw;

    motor->tx_buf[motor->tx_offset] = (uint8_t)(bits >> 8);
    motor->tx_buf[motor->tx_offset + 1U] = (uint8_t)(bits & 0xFFU);
}

/* ---------------- 外部接口 ---------------- */

void Motor_DJI_Set_Control_Method(Motor_DJI *motor, Motor_DJI_Control_Method method)
{
    if (motor == NULL)
    {
        return;
    }

    motor->method = method;
    PID_Reset(&motor->pid_angle);
    PID_Reset(&motor->pid_omega);
}

void Motor_DJI_Set_Target_Torque(Motor_DJI *motor, float torque)
{
    if (motor == NULL)
    {
        return;
    }

    motor->target_torque = torque;
}

void Motor_DJI_Set_Target_Omega(Motor_DJI *motor, float omega)
{
    if (motor == NULL)
    {
        return;
    }

    motor->target_omega = omega;
}

void Motor_DJI_Set_Target_Angle(Motor_DJI *motor, float angle)
{
    if (motor == NULL)
    {
        return;
    }

    motor->target_angle = angle;
}

void Motor_DJI_Set_PID_Gains(Motor_DJI *motor,
                             float angle_kp, float angle_ki, float angle_kd,
                             float omega_kp, float omega_ki, float omega_kd)
{
    if (motor == NULL)
    {
        return;
    }

    motor->pid_angle.Kp = angle_kp;
    motor->pid_angle.Ki = angle_ki;
    motor->pid_angle.Kd = angle_kd;
    PID_Reset(&motor->pid_angle);

    motor->pid_omega.Kp = omega_kp;
    motor->pid_omega.Ki = omega_ki;
    motor->pid_omega.Kd = omega_kd;
    PID_Reset(&motor->pid_omega);
}

/************************ COPYRIGHT(C) USTC-ROBOWALKER **************************/
