/*
功能：根据k230传回的误差数据调整步进电机，移动激光点到目标位置
三种方法：
1.根据error_x error_y独立控制上下两个步进电机
2.综合两个误差计算两个步进电机的速度比例进行控制（当前效果不好）
3.误差大于死区时挪动一个固定步长，不进行pid

接线：
1.下电机：IN1-PA0 IN2-PA1 IN3-PA2 IN4-PA3
2.上电机：IN1-PA4 IN2-PA5 IN3-PA6 IN4-PA7
3.激光头：信号线-PB12
4.k230：	T-PA10 R-PA9 GND看情况，保证共地即可


*/







#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Timer.h"
#include "Key.h"
#include "stepper_motor.h"
#include "PID.h"
#include "UART.h"
#include "LED.h"


uint8_t Key1=0, Key2=0;
extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;

int main(void)
{
	/*模块初始化*/
	OLED_Init();		//OLED初始化
	StepperMotor_Init();
	Key_Init();
	UART_K230_Init();
	PID_Init();
	LED_Init();
	
	Delay_ms(100);
	/*显示静态字符串*/
	
	GPIO_SetBits(GPIOB, GPIO_Pin_12);
	StepperMotor_Set(1, 500, 5);
	while (1)
	{
		UART_K230_DataHandle();
		step_motor_PidControl();
//		step_motor_AngleControl();
//		step_move_const_steps();
//		StepperMotor_Set(1, 500, 5);
		
//		StepperMotor_SetSpeed(1, 500);
//		StepperMotor_SetDirection(1, CLOCKWISE);
//		StepperMotor_Step(1, 3);
		
//		StepperMotor_SetSpeed(0, 4000);
//		StepperMotor_RotateContinuous(0);
		
		
		OLED_ShowSignedNum(1, 1, x_error, 4);
		OLED_ShowSignedNum(1, 8, y_error, 4);
		OLED_ShowSignedNum(2, 1, stepbottom->output, 4);
		OLED_ShowSignedNum(2, 8, steptop->output, 4);
		
		Delay_ms(500);
		
	}
}
