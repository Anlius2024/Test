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
4.k230：	T(黄)-PA10 R(绿)-PA9 GND看情况，保证共地即可


*/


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

/*------功能：定义菜单操作相关变量------*/
u8g2_t u8g2;
uint8_t MOTOR_State = 0;  //电机状态

uint8_t Key1=0, Key2=0;
extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;
int32_t sp = 5000;

void RCC_Configuration(void)
{
	RCC_HSE_Configuration();									//外部时钟72M
}       
    
void SysConfiguration(void)
{
	RCC_Configuration();										//时钟配置
	OLED12864_IoInit();											//IIC OLED 端口初始化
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
	SysConfiguration();
	u8g2_Init();
	u8g2_ClearDisplay(&u8g2);
//	Button_Init(); // 初始化按钮
	StepperMotor_Init();  //步进电机初始化
	OLED_Init();		//OLED初始化
	Key_Init();
	UART_K230_Init();
	PID_Init();
	LED_Init();
	
	Delay_ms(100);
	GPIO_SetBits(GPIOB, GPIO_Pin_12);
	
	while (1)
	{
		UI_Main_Display();
		
		if(Key_GetNum()){
			Serial_SendString("#snap$");
			Delay_ms(50);
		}
		
		UART_K230_DataHandle();
		step_motor_PidControl();

//		StepperMotor_SetDirection(1, CLOCKWISE);
//        StepperMotor_SetSpeed(1, 60000);
////		step_motor_SetHz(1, 1);
//        StepperMotor_RotateContinuous(1);	
		
		
		
		OLED_ShowSignedNum(1, 1, x_error, 4);
		OLED_ShowSignedNum(1, 8, y_error, 4);
		OLED_ShowSignedNum(2, 1, stepbottom->output, 4);
		OLED_ShowSignedNum(2, 8, steptop->output, 4);
		
//		Delay_ms(1);
		
//		if (event1 == BUTTON_EVENT_CLICK) {  
//				MOTOR_State = 2;                  //反转
//				StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
//        StepperMotor_SetSpeed(1, 20000);
//        StepperMotor_RotateContinuous(1);			
//		}	
//		if (event2 == BUTTON_EVENT_CLICK) { 
//				MOTOR_State = 0;                  //停止
//				StepperMotor_Stop(1);  // 优雅停止
//				
//		}
	}
}
