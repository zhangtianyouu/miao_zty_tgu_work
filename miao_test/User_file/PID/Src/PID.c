//
// Created by Administrator on 2026/10/13.
//


#include "PID.h"


static float PID_Clamp(float value, float limit){
    if (value > limit){
        return limit;
    }
    if (value < -limit){
        return -limit;
    }
    return value;
}


void PID_Init(PID_Controller *pid,float Kp,float Ki,float Kd,float setpoint,float dt){
    if (pid == 0){
        return;
    }
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->setpoint = setpoint;

    if (dt > 0.0f){
        pid->dt = dt;
    }
    else{
        pid->dt = 0.01f;
    }

    pid->error = 0.0f;
    pid->prev_error = 0.0f;
    pid->integral = 0.0f;
    pid->derivative = 0.0f;
    pid->output = 0.0f;
    pid->integral_limit = 0.0f;
    pid->output_limit = 0.0f;
}


void PID_SetLimits(PID_Controller *pid,float integral_limit,float output_limit){
    if (pid == 0){
        return;
    }
    if (integral_limit < 0.0f){
        integral_limit = 0.0f;
    }
    if (output_limit < 0.0f){
        output_limit = 0.0f;
    }
    pid->integral_limit = integral_limit;
    pid->output_limit = output_limit;
    pid->integral = PID_Clamp(pid->integral,pid->integral_limit);
    pid->output = PID_Clamp(pid->output,pid->output_limit);
}

void PID_SetTarget(PID_Controller *pid,float setpoint){
    if (pid == 0){
        return;
    }
    pid->setpoint = setpoint;
}


float PID_Compute(PID_Controller *pid,float measured_value){
    float proportional;
    float integral_term;
    float derivative_term;

    if (pid == 0){
        return 0.0f;
    }

    if (pid->dt <= 0.0f){
        return pid->output;
    }

    /* 计算误差 */
    pid->error = pid->setpoint - measured_value;

    /* 比例项 */
    proportional = pid->Kp * pid->error;

    /* 积分项 */
    pid->integral += pid->error * pid->dt;
    pid->integral = PID_Clamp(pid->integral,pid->integral_limit);
    integral_term = pid->Ki * pid->integral;

    /* 微分项 */
    pid->derivative =(pid->error - pid->prev_error) / pid->dt;
    derivative_term = pid->Kd * pid->derivative;
    pid->prev_error = pid->error;

    /* PID 输出 */
    pid->output =proportional + integral_term + derivative_term;

    /* 限制输出范围 */
    pid->output = PID_Clamp(pid->output,pid->output_limit);

    return pid->output;
}


void PID_Reset(PID_Controller *pid){
    if (pid == 0){
        return;
    }

    pid->error = 0.0f;
    pid->prev_error = 0.0f;
    pid->integral = 0.0f;
    pid->derivative = 0.0f;
    pid->output = 0.0f;
}
