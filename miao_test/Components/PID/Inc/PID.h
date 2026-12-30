//
// Created by Administrator on 2026/10/13.
//

#ifndef _10_10_PID_H
#define _10_10_PID_H


typedef struct{
    float Kp;
    float Ki;
    float Kd;
    float setpoint;
    float dt;
    float error;
    float prev_error;
    float integral;
    float derivative;
    float integral_limit;
    float output_limit;
    float output;

} PID_Controller;


void PID_Init(PID_Controller *pid,float Kp,float Ki,float Kd,float setpoint,float dt);


void PID_SetLimits(PID_Controller *pid,float integral_limit,float output_limit);


void PID_SetTarget(PID_Controller *pid,float setpoint);


float PID_Compute(PID_Controller *pid,float measured_value);


void PID_Reset(PID_Controller *pid);


#endif



