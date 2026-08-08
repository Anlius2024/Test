#include "stm32f10x.h"                  // Device header
#include "RCC.h"
#include "Delay.h"
#include "IIC_OLED.h"
#include "u8g2.h"
//#include "button.h"
#include "stdio.h"
#include "stepper_motor.h"
#include "OLED.h"
#include "Key.h"
#include "PID.h"
#include "UART.h"
#include "LED.h"
#include "Timer.h"

#include "usart2.h"
#include "jy61p.h"


/*
1.step_bottom IN1 PB6	IN4 PB9		step_top IN1 PB12	IN4 PB15
2.laser		PA

4.k230：	T(黄)-PA10 R(绿)-PA9 GND看情况，保证共地


中断优先级
k230	0 0
jy61p	1 1



*/










/*------功能：定义菜单操作相关变量------*/
u8g2_t u8g2;
uint8_t MOTOR_State = 0;  //电机状态

uint8_t Key1=0, Key2=0;
uint8_t count = 0;
uint8_t first_search = 1, search_direct = 0;	//CLOCKWISE = 0，向右转
extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;
extern StepMotor MotorBottom, MotorTop;
extern uint8_t shot;
extern Key key1, key2;

int32_t sp = 5000;
uint16_t search_board_count = 0;
uint8_t first_in = 1, yaw_control_end = 0;

int16_t yaw_dead = 10;			//如果转动角度差小于该值，认为已经转到指定角度
int16_t initial_yaw = 0;
extern float Roll,Pitch,Yaw;

void RCC_Configuration(void)
{
	RCC_HSE_Configuration();									//外部时钟72M
}       
    
void SysConfiguration(void)
{
	RCC_Configuration();										//时钟配置
//	OLED12864_IoInit();											//IIC OLED 端口初始化
}
uint8_t u8g2_gpio_and_delay_stm32(U8X8_UNUSED u8x8_t *u8x8, U8X8_UNUSED uint8_t msg, U8X8_UNUSED uint8_t arg_int, U8X8_UNUSED void *arg_ptr)
{
	switch(msg)
		{
			case U8X8_MSG_DELAY_MILLI://实现延迟的函数arg_int包含毫秒数
				Delay_ms(arg_int);
			break;
		
			case U8X8_MSG_DELAY_10MICRO://延迟10us的功能
				Delay_ms(10);
			break;
		
			case U8X8_MSG_DELAY_100NANO://延迟100ns的功能 
				__NOP();
			break;
			case U8X8_MSG_GPIO_I2C_CLOCK:
				if (arg_int) IIC_OLED_SCL_HIGH();
				else IIC_OLED_SCL_LOW();
			break;
			case U8X8_MSG_GPIO_I2C_DATA:
				if (arg_int) IIC_OLED_SDA_HIGH();
				else IIC_OLED_SDA_LOW();
			break;
			default:
				return 0; //收到未实现的消息，返回0表示错误
	}
	return 1; // 命令已成功处理。
}

void u8g2_Init(void) {

	u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u8g2, U8G2_R0, u8x8_byte_sw_i2c, u8g2_gpio_and_delay_stm32); //U8G2_MIRROR_VERTICAL
	u8g2_InitDisplay(&u8g2); //向显示器发送初始化序列，之后显示器处于睡眠模式
	u8g2_SetPowerSave(&u8g2, 0); //唤醒显示器

	u8g2_ClearBuffer(&u8g2);     // 清空显示缓冲区
	u8g2_SendBuffer(&u8g2);         // 将缓冲区内容发送到显示屏
}

void UI_Main_Display()
{
//		u8g2_ClearBuffer(&u8g2); // 清除缓冲区
//		u8g2_SetFont(&u8g2,u8g2_font_lunar);
//		u8g2_DrawUTF8(&u8g2,12, 16, "步进电机控制");
//		if(MOTOR_State == 0){u8g2_DrawUTF8(&u8g2,12, 40, "方向:停止");}
//		if(MOTOR_State == 1){u8g2_DrawUTF8(&u8g2,12, 40, "方向:正转");}
//		if(MOTOR_State == 2){u8g2_DrawUTF8(&u8g2,12, 40, "方向:反转");}
		u8g2_SendBuffer(&u8g2);  //发送到缓存显示
}


int main(void)
{
//	SysConfiguration();
	u8g2_Init();
//	u8g2_ClearDisplay(&u8g2);
	Key_Init(); 			// 初始化按钮
	Timer2_Init();
	StepperMotor_Init();  	//步进电机初始化
	OLED_Init();			//OLED初始化
	UART_K230_Init();		//k230串口初始化
	PID_Init();
	LED_Init();
	usart2_Init(9600);		//陀螺仪初始化
	
	Delay_ms(100);
//	GPIO_SetBits(GPIOB, GPIO_Pin_12);
	
	while (1)
	{
//		UI_Main_Display();
		
		count++;
		search_board_count++;
		
		UART_K230_DataHandle();
		
		step_motor_PidControl();
		
		
//		Key1 = Key_GetEvent(&key1);
//        Key2 = Key_GetEvent(&key2);
		
//		if(Key_GetNum() == 1){
//			step_motor_yaw_control(Yaw);
////			MotorBottom.count = 18;
////			StepperMotor_SetDirection(0, CLOCKWISE);
////			StepperMotor_Step(0, 256);
////			OLED_ShowNum(4, 1, MotorBottom.stepsRemaining, 4);
//		}
		
//		if(Key_GetEvent(&key1) == 1){
////			MotorBottom.count = 18;
////			MotorTop.count = 18;
////			StepperMotor_SetDirection(0, CLOCKWISE);
////			StepperMotor_Step(0, 256);	//512对应顺时针转90度，单步0.17578度
////			OLED_ShowNum(3, 8, 1, 1);
//			if(first_in == 1){
//				step_motor_yaw_control(Yaw);
//				search_direct = 0;	//初始向左转
//				first_in = 0;
//			}
//			
////			x_error = -6666;
//			if(StepperMotor_IsRunning(0) == 0){
//				yaw_control_end = 1;
//			}
//			if(yaw_control_end == 1){
//				step_motor_PidControl();
//			}
//		}
//				
//				
////				// 寻找模式
////				if(x_error == -6666 && search_board_count > 100)
////				{
////					search_board_count = 0;
////					MotorBottom.count = 20;
////					search_direct = !search_direct;
////					OLED_ShowNum(1, 15, search_direct, 1);
////					if(search_direct == 0){
////						StepperMotor_SetDirection(0, CLOCKWISE);
////					}else{
////						StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
////					}
////					
////					if (first_search == 1)	//第一次转小角度一点
////					{				
////						StepperMotor_Step(0, 256);	//转45度
////						first_search = 0;
////					}
////					else
////					{
////						StepperMotor_Step(0, 512);	//转90度
////					}
////				}
////			else
////			{
////				step_motor_PidControl();
////			}

//		else if(Key2 == 1){
//			if(first_in == 1){
//				step_motor_yaw_control(Yaw);
//				search_direct = 1;	//初始向右转
//				first_in = 0;
//			}
//			if(StepperMotor_IsRunning(0) == 0){
//				yaw_control_end = 1;
//			}
//			if(yaw_control_end == 1){
//				step_motor_PidControl();
//			}
//		}
//			
//			
//			
////			// 寻找模式
////			if(x_error == -6666 && search_board_count > 100)
////			{
////				search_board_count = 0;
////				MotorBottom.count = 18;
////				search_direct = (search_direct + 1)%2;
////				StepperMotor_SetDirection(0, search_direct);
////				if (first_search == 1)	//第一次转小角度一点
////				{				
////					StepperMotor_Step(0, 256);	//转45度
////					first_search = 0;
////				}
////				else
////				{
////					StepperMotor_Step(0, 512);	//转90度
////				}
////			}
////			else
////			{
////				step_motor_PidControl();
////			}
//		
//		
//		
////		step_motor_PidControl();
		
		
		
		
		if(shot == 1){
			GPIO_SetBits(GPIOA, GPIO_Pin_8);
			OLED_ShowNum(3, 15, 1, 1);
		}
//		GPIO_SetBits(GPIOA, GPIO_Pin_12);

		
		
		OLED_ShowSignedNum(1, 1, x_error, 4);
		OLED_ShowSignedNum(1, 8, y_error, 4);
		OLED_ShowSignedNum(2, 1, stepbottom->output, 4);
		OLED_ShowSignedNum(2, 8, steptop->output, 4);
		OLED_ShowNum(3, 1, count, 4);
		OLED_ShowSignedNum(3, 8, (int16_t)Yaw, 4);
		
		Delay_ms(5);
		
	}
}
