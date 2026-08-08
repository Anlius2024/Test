#ifndef __STEPPER_MOTOR_H
#define __STEPPER_MOTOR_H

#include "stm32f10x.h"

// 引脚定义
#define MOTOR_Bottom_PORT GPIOB
#define MOTOR_Top_PORT GPIOB
#define MOTOR_Bottom_PIN1 GPIO_Pin_6
#define MOTOR_Bottom_PIN2 GPIO_Pin_7
#define MOTOR_Bottom_PIN3 GPIO_Pin_8
#define MOTOR_Bottom_PIN4 GPIO_Pin_9
#define MOTOR_Top_PIN1 GPIO_Pin_12
#define MOTOR_Top_PIN2 GPIO_Pin_13
#define MOTOR_Top_PIN3 GPIO_Pin_14
#define MOTOR_Top_PIN4 GPIO_Pin_15

// 旋转方向
typedef enum {
    CLOCKWISE = 0,
    COUNTER_CLOCKWISE = 1
} MotorDirection;

typedef struct {
	uint8_t motorNum;
    uint16_t motorSpeed; // 默认速度 1000us = 1ms
	MotorDirection motorDirection;
	uint8_t currentStep;
	uint8_t isRunning; // 加volatile保证中断访问安全
	uint16_t stepsRemaining;    // 用于步数控制
	uint16_t count;
} StepMotor;


// 速度范围 (us)，us和hz要同步修改，count不应超过18，即最大hz 555
#define MIN_COUNT 500   // 50000us = 50ms	20Hz
#define MAX_COUNT 20000  // 2000000us = 2000ms	0.5Hz
#define MAX_Hz 15   // 50000us = 50ms	20Hz
#define MIN_Hz 1  // 1000000us = 1000ms	1Hz
#define dead_line 10
#define Base_us 2000
#define Base_Hz 10
#define Const_Steps 5

// 速度范围 (us)，us和hz要同步修改
//#define MIN_SPEED 500   // 50000us = 50ms	20Hz
//#define MAX_SPEED 20000  // 500000us = 500ms	2Hz
//#define MAX_Hz 20   // 50000us = 50ms	20Hz
//#define MIN_Hz 0.5  // 1000000us = 1000ms	1Hz
//#define dead_line 20
//#define Base_us 2000
//#define Base_Hz 10
//#define Const_Steps 5

// 函数声明
void StepperMotor_Init(void);
void StepperMotor_SetSpeed(uint8_t motorNum, uint16_t speed_us);
void StepperMotor_SetDirection(uint8_t motorNum, MotorDirection direction);
void StepperMotor_Step(uint8_t motorNum, uint16_t steps);
void StepperMotor_RotateContinuous(uint8_t motorNum);
void StepperMotor_Stop(uint8_t motorNum);
uint8_t StepperMotor_IsRunning(uint8_t motorNum);

void step_motor_SetHz(uint8_t motorNum, float Hz);
void step_motor_PidControl();
void step_motor_yaw_control(float yaw, float pitch);

void step_motor_A_draw();
void step_motor_C_draw();
void step_motor_D_draw();
void step_motor_B_draw();

#endif /* __STEPPER_MOTOR_H */
