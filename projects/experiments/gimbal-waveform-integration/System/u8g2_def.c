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

u8g2_t u8g2;
uint8_t MOTOR_State = 0;  //电机状态
uint8_t Key1=0, Key2=0;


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