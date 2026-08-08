#ifndef __PID_H__
#define __PID_H__

//速度环原数据 10 0.08 0.5
//速度为1时的数据 ?15 0.08 1；0.007 0.00 0.002；0.01 0.00 0.003
//速度为1.5时的数据 15 0.08 1；0.01 0.00 0.002；0.015 0.00 0.003
//速度为2时的数据 ?15 0.08 1；0.015 0.00 0.006；0.023 0.00 0.006

#define Speed_Kp 		( 15 )
#define Speed_Ki 		( 0.08 )
#define Speed_Kd 		( 1.5 )
#define position_Kp		( 0.015 )
#define position_Ki		( 0.00 )
#define position_Kd 	( 0.006 )
#define theta_Kp 		( 0.023 )
#define theta_Ki 		( 0.00 )
#define theta_Kd 		( 0.006 )

#define step_Kp 		( 0.05 )
#define step_Ki 		( 0.00 )
#define step_Kd 		( 0.05 )

#define ZhouChang (0.2056)
#define FenBianLv (65)
#define CaiYangTime (0.1)

typedef struct{
    float Kp;
	float Ki;
	float Kd;
	float error_now;
	float error_last;
	float Integral;
    float output;
} PIDController;

//PIDController *Speed0, *Speed1, *Speed2, *Speed3, *position, *theta, *stepbottom, *steptop;

void PID_Init(void);
void PID_Calculate(PIDController *pid, float error);
//float PID_SpeedCal(int32_t encoder);
//void PID_MotorControl_One(int8_t MotorNum, float encoder, float target_speed);
//void PID_OpenMv_Position(int8_t bottom_x);
//void PID_OpenMv_theta(int8_t theta_x);
//void PID_OpenMv_AutoControl(void);

#endif