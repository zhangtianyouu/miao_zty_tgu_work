/**
 * @file motor_dji.h
 * @brief 大疆电机驱动（C 版）——GM6020 / C620 / C610，电流（力矩）控制
 *
 * 设计要点：
 *   1. 底层只输出「电流刻度」，速度环、角度环由本文件里的两级 PID_Controller 完成；
 *   2. 发送走 drv_can 的共享缓冲区（CAN1_0x1fe_Tx_Data 等），
 *      4 台电机共用一个 8 字节帧，1 ms 统一发出，天然支持多台；
 *   3. 接收由 Motor_DJI_RxDispatch() 按 (总线, 帧ID) 认领，
 *      不是自己的帧直接忽略，以后加达妙等型号只需再加一个 Dispatch；
 *   4. 失联检测：100 ms 内没有新反馈 → OFFLINE → 输出强制 0。
 *
 * 帧约定（经典帧, 1 Mbit/s, 8 字节, 大端）：
 *   GM6020 电流控制：ID1~4 → 0x1FE，ID5~7 → 0x2FE；±16384 ↔ ±3 A
 *   GM6020 反馈    ：ID1~7 → 0x205~0x20B
 *   C620/C610      ：ID1~4 → 0x200，ID5~8 → 0x1FF；反馈 0x201~0x208
 *                    C620 ±16384 ↔ ±20 A，C610 ±10000 ↔ ±10 A
 *
 * 注意：C620 与 GM6020 的反馈 ID 在 0x205~0x208 上重叠，
 *       同一条 CAN 总线上不要混挂这两种电机。
 *
 * PID 说明（用的是你工程里的 PID.c）：
 *   你这份 PID 的积分乘了 dt、微分除了 dt，所以 Ki 的量纲是「每秒」，
 *   比常见的「每步累加」写法大 1/dt 倍（dt=0.001 时大约大 1000 倍），
 *   Kd 则小 1000 倍。调参时不要直接套用网上按步长的整定值。
 */

#ifndef MOTOR_DJI_H
#define MOTOR_DJI_H

#include "drv_can.h"
#include "PID.h"
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 编码器一圈刻度 */
#define MOTOR_DJI_ENCODER_PER_ROUND     8192.0f
/* rpm → rad/s */
#define MOTOR_DJI_RPM_TO_RADPS          (2.0f * 3.14159265358979323846f / 60.0f)
/* 最多同时注册的电机数量 */
#define MOTOR_DJI_MAX_COUNT             8U
/* 失联判定周期, 单位 ms */
#define MOTOR_DJI_ALIVE_PERIOD_MS       100U
/* 控制周期, 单位 s, 与 1 ms 定时器一致 */
#define MOTOR_DJI_DT                    0.001f
/* 角度环输出的角速度上限, rad/s */
#define MOTOR_DJI_OMEGA_TARGET_MAX      25.0f

typedef enum
{
    MOTOR_DJI_TYPE_C620 = 0,    /* M3508 + C620, 电流控制 */
    MOTOR_DJI_TYPE_C610,        /* M2006 + C610, 电流控制 */
    MOTOR_DJI_TYPE_GM6020,      /* GM6020, 电流控制 */
} Motor_DJI_Type;

typedef enum
{
    MOTOR_DJI_STATUS_OFFLINE = 0,
    MOTOR_DJI_STATUS_ONLINE,
} Motor_DJI_Status;

typedef enum
{
    MOTOR_DJI_CTRL_TORQUE = 0,  /* 直接给力矩 */
    MOTOR_DJI_CTRL_OMEGA,       /* 速度环 */
    MOTOR_DJI_CTRL_ANGLE,       /* 角度环 + 速度环 */
} Motor_DJI_Control_Method;

/**
 * @brief 处理后的反馈
 */
typedef struct
{
    float    angle;             /* 减速箱后角度, rad, 多圈连续 */
    float    omega;             /* 减速箱后角速度, rad/s */
    float    torque;            /* 减速箱后力矩, Nm */
    float    temperature;       /* 温度, ℃ */
    int32_t  total_encoder;     /* 累计编码器值 */
    int32_t  total_round;       /* 累计圈数 */
    uint16_t encoder;           /* 本帧原始编码器 0~8191 */
    uint16_t pre_encoder;       /* 上一帧编码器 */
    int16_t  speed_rpm;         /* 原始转速, rpm */
    int16_t  current_raw;       /* 原始电流刻度 */
} Motor_DJI_Feedback;

/**
 * @brief 电机对象
 */
typedef struct Motor_DJI
{
    /* 配置 */
    Motor_DJI_Type       type;
    FDCAN_HandleTypeDef *bus;
    uint8_t              id;            /* 1~8 */
    uint16_t             rx_id;         /* 反馈帧 ID */
    uint16_t             tx_id;         /* 控制帧 ID */
    uint8_t             *tx_buf;        /* 指向 drv_can 的共享发送缓冲区 */
    uint8_t              tx_offset;     /* 在该缓冲区中的字节偏移 */
    float                gearbox;       /* 减速比, GM6020 = 1 */
    float                torque_per_amp;/* 减速前力矩系数, Nm/A */
    float                out_per_amp;   /* 输出刻度/安培 */
    float                out_max;       /* 输出刻度上限 */
    float                max_torque;    /* 减速箱后最大力矩, Nm */

    /* 反馈 */
    Motor_DJI_Feedback   feedback;

    /* 状态 */
    Motor_DJI_Status         status;
    Motor_DJI_Control_Method method;
    uint32_t                 flag;      /* 收到反馈就 +1, 用于失联判定 */
    uint32_t                 pre_flag;

    /* 控制 */
    PID_Controller pid_angle;
    PID_Controller pid_omega;
    float target_angle;     /* rad */
    float target_omega;     /* rad/s */
    float target_torque;    /* Nm */
    float ff_omega;         /* 前馈角速度, rad/s */
    float ff_torque;        /* 前馈力矩, Nm */
    float out;              /* 输出刻度 */

    uint8_t registered;
} Motor_DJI;

/**
 * @brief 注册并初始化一台大疆电机
 * @return 0 = 成功, 1 = 参数非法, 2 = 注册表已满, 3 = 同总线同 ID 重复
 */
uint8_t Motor_DJI_Init(Motor_DJI *motor, Motor_DJI_Type type, FDCAN_HandleTypeDef *bus, uint8_t id);

/**
 * @brief 接收分发, 在 CAN 接收回调里调用（对所有帧都可以调, 内部自己认领）
 * @return 1 = 本帧被某台大疆电机认领, 0 = 不认识
 */
uint8_t Motor_DJI_RxDispatch(FDCAN_HandleTypeDef *bus, uint16_t std_id, uint8_t *data);

/**
 * @brief 1 ms 周期调用：算 PID → 写共享缓冲区 → 统一发帧
 */
void Motor_DJI_TIM_1ms_Callback(void);

/**
 * @brief 100 ms 周期调用：失联检测
 */
void Motor_DJI_TIM_100ms_Alive_Callback(void);

void Motor_DJI_Set_Control_Method(Motor_DJI *motor, Motor_DJI_Control_Method method);
void Motor_DJI_Set_Target_Torque(Motor_DJI *motor, float torque);
void Motor_DJI_Set_Target_Omega(Motor_DJI *motor, float omega);
void Motor_DJI_Set_Target_Angle(Motor_DJI *motor, float angle);

/**
 * @brief 一次性设定角度环和速度环三个增益（清空积分）
 */
void Motor_DJI_Set_PID_Gains(Motor_DJI *motor,
                             float angle_kp, float angle_ki, float angle_kd,
                             float omega_kp, float omega_ki, float omega_kd);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_DJI_H */

/************************ COPYRIGHT(C) USTC-ROBOWALKER **************************/
