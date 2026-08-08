#include "stm32f10x.h"                  // Device header
#include "RCC.h"
#include "Delay.h"
#include "IIC_OLED.h"
#include "u8g2.h"
#include "u8g2_def.h"
//#include "button.h"
#include "stdio.h"
#include "stepper_motor.h"
#include "OLED.h"
#include "Key.h"
#include "PID.h"
#include "UART.h"
#include "LED.h"

#include "WaveForm.h"
#include "Timer.h"
#include "Encoder.h"						
#include "AD.h"

/*
功能：根据k230传回的误差数据调整步进电机，移动激光点到目标位置
三种思路：
1.根据error_x error_y独立控制上下两个步进电机
2.综合两个误差计算两个步进电机的速度比例进行控制（当前效果不好）
3.误差大于死区时挪动一个固定步长，不进行pid

接线：
1.下电机：IN1-PA0 IN2-PA1 IN3-PA2 IN4-PA3
2.上电机：IN1-PA4 IN2-PA5 IN3-PA6 IN4-PA7
3.激光头：信号线-PB12
4.k230：	T(黄)-PA10 R(绿)-PA9 GND看情况，保证共地


*/

/*
Key1 PA1(电平缩放参数)	Key2 PA2(Run)	Key3 PA3(切换页面)	Key4 PB10(snapshot) 	Key5 PB11()






*/
//注意使用前要先将主频降至56M才能正常使用
//OLED  SCK接PB8,SDA接PB9
//按键IO口 PA4,PA6,PA3
//旋转编码器IO口 PB0,PB1
//ADC输入口PA0

#define Freqcumulative 30								//周期累计次数

uint32_t Waveform_Coordinate;							//波形刷新起始点
uint16_t VoltageMAX,VoltageMin;							//电压最大值与最小值
float Freq_Cumulative,Freq_Cycle,Freq_Freq,Freq_Float; 	//周期累计值，周期，频率，频率（浮点数）
float VoltageMax_Float,VoltageMin_Float;				//电压最大值与最小值（浮点数）
int8_t TG_Voltage;										//触发电平值
uint16_t Freq_DMACount;									//周期，DMA运行计次数
int8_t Page1,Page2,Page3;								//页面标志位
int8_t menu_K1,menu_K2,menu_K3,menu_YS=1,menu_XS=1,Scale1=1,Scale2=1;


/*------功能：定义菜单操作相关变量------*/
extern u8g2_t u8g2;
extern uint8_t MOTOR_State;  //电机状态
extern uint8_t Key1, Key2;
extern uint8_t Key_1NB,Key_2NB,Key_3NB,Key_4NB,Key_5NB;


extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;
int32_t sp = 5000;




int main(void)
{
	SysConfiguration();
	u8g2_Init();
	u8g2_ClearDisplay(&u8g2);
//	Button_Init(); // 初始化按钮
	StepperMotor_Init();  //步进电机初始化
			//OLED初始化
	Key_Init();
	UART_K230_Init();
	PID_Init();
	LED_Init();
	
	OLED_Init();
	Encoder_Init();
	AD_Init();
	Timer4_Init();  //按键检测定时器
	
	
	
	
	Delay_ms(100);
	GPIO_SetBits(GPIOA, GPIO_Pin_12);
	

//	uint16_t send_data[5][2] = {{100, 100}, {500, 100}, {500, 500}, {100, 500}, {100, 100}};
//	UART_K230_SendCurve(send_data, 5);
//	Delay_ms(1000);
	
	while (1)
	{
		UI_Main_Display();

		if(Key_4()){
			Serial_SendString("#snap$");
			Key_4NB = 0;
			OLED_ShowString(3, 1, "debug1");
			Delay_ms(50);
		}
		
		UART_K230_DataHandle();
		step_motor_PidControl();


//		StepperMotor_SetDirection(0, CLOCKWISE);
////        StepperMotor_SetSpeed(0, 60000);
//		step_motor_SetHz(0, 5);
//        StepperMotor_RotateContinuous(0);	
//		StepperMotor_SetDirection(1, CLOCKWISE);
////        StepperMotor_SetSpeed(1, 60000);
//		step_motor_SetHz(1, 5);
//        StepperMotor_RotateContinuous(1);	
		
		
		OLED_ShowSignedNum(1, 1, x_error, 4);
		OLED_ShowSignedNum(1, 8, y_error, 4);
		OLED_ShowSignedNum(2, 1, stepbottom->output, 4);
		OLED_ShowSignedNum(2, 8, steptop->output, 4);
		
		Delay_ms(5);

	}
	
//	while (1)
//	{
////		Key_Loop();
//		menu_K1 = Key_1();		//获取键码
//		menu_K2 = Key_2();		//获取键码
//		menu_K3 = Key_3();		//获取键码
//		
//		VoltageMAX = AD_GetvalueMax();							//获取AD最大值
//		VoltageMax_Float = ((float)VoltageMAX) / 4095 * 3.3;	//AD最大值换算成电压
//		VoltageMin = AD_GetvalueMin();							//获取AD最小值
//		VoltageMin_Float = ((float)VoltageMin) / 4095 * 3.3;	//AD最小值换算成电压
//	
//		switch(menu_K2)//按键2切换选择DMA运行或暂停
//		{
//			case 1://DMA运行
//				ADCDMA_Start();
//				Freq_DMACount ++;			//DMA运行计次
//				Freq_Cumulative += Freq();	//周期累加，用于计算
//			break;
//		/*-------------------------------*/
//			case 2://DMA暂停
//				DMA_Cmd(DMA1_Channel1, DISABLE);
//			break;
//		}
//	/*--------------------------------------------------------------------------------*/
//		switch(menu_K3)//按键3切换选择显示页面
//		{
//			case 1: //一级页面
//				Page2 = 1;		//挂起第二页标志位
//				while(Page1)	//OLED清屏
//				{
//					OLED_Clear();
//					Page1 = 0;
//				}		
//				OLED_ShowPage1(menu_K2);//显示第一页面固定不动的符号和单位
//			
//				switch(menu_K1)//按键1切换选择调节各种参数
//				{
//					case 1://触发电平参数
//						TG_Voltage+=Encoder_Get();
//						if(TG_Voltage < 0)	
//							TG_Voltage = 48; 
//						if(TG_Voltage >= 49)	
//							TG_Voltage = 0;
//						break;
//				/*-------------------------------*/
//					case 2://Y轴缩放参数
//						menu_YS += Encoder_Get();
//						if(menu_YS > 10)	
//							menu_YS = 1;
//						if(menu_YS <= 0)	
//							menu_YS = 10;
//						OLED_Cursor(1); //小三角光标刷新
//						break;
//				/*-------------------------------*/
//					case 3://X轴缩放参数
//						menu_XS += Encoder_Get();
//						if(menu_XS > 30)	
//							menu_XS = 1;
//						if(menu_XS <= 0) 
//							menu_XS = 30;
//						OLED_Cursor(2); //小三角光标刷新
//						break;
//				}
//	/*--------------------------------------------------------*/
//				Scale1 = menu_XS;
//				Scale2 = menu_YS;
//				AD_GetWaveForm(Scale1,Scale2,1);	//获取波形数据
//				Waveform_Coordinate = Get_Triggervoltage(TG_Voltage);//触发电平转成刷新坐标点位
//				OLED_ShowNum(2,15,menu_YS,2);		//显示Y轴缩放参数
//				OLED_ShowNum(3,15,menu_XS,2);		//显示X轴缩放参数
//				
//				Freq_Cumulative = 0;				//累计清零，防止溢出
//				Freq_Cycle=Freq() * 0.5 * Scale1;	//计算周期
//				OLED_ShowNum(1,10,Freq_Cycle,3);	//显示周期
//				OLED_ShowNum(1,14,(uint16_t)(Freq_Cycle * 10) % 10,1);	//显示周期（小数）

//				OLED_ShowNum(1,5,VoltageMin_Float,1);						//显示电压最小值
//				OLED_ShowNum(1,7,(uint16_t)(VoltageMin_Float * 10) % 10,1);	//显示电压最小值（小数）
//				OLED_ShowNum(1,1,VoltageMax_Float,1);						//显示电压最大值
//				OLED_ShowNum(1,3,(uint16_t)(VoltageMax_Float * 10) % 10,1); //显示电压最大值（小数）
//						
//				OLED_CursorRefresh();		//OLED小三角光标区域刷新
//				OLED_DrawLine(94,63 - TG_Voltage,99,63 - TG_Voltage); //显示触发电平小横线
//				OLED_ShowADWaveForm(Waveform_Coordinate);	//显示波形
//			break;
//	/*--------------------------------------------------------------------------------*/
//			case 2: //二级页面
//				Page3 = 1;		//挂起第三页标志位
//				while(Page2)  //OLED清屏
//				{
//					OLED_Clear();
//					Page2 = 0;
//				}
//								
//				TG_Voltage += Encoder_Get();//触发电平参数
//				if(TG_Voltage < 0)	
//					TG_Voltage = 63; 
//				if(TG_Voltage >= 64)	
//					TG_Voltage = 0;
//				
//				AD_GetWaveForm(Scale1,Scale2,2);		//获取波形数据
//				Waveform_Coordinate = Get_Triggervoltage(TG_Voltage);	//触发电平转成刷新坐标点位
//				OLED_DrawLine(122,63 - TG_Voltage,127,63 - TG_Voltage); //触发电平小横线
//				OLED_ShowPage2(Waveform_Coordinate);	//OLED全屏刷新
//			break;
//	/*--------------------------------------------------------------------------------*/			
//			case 3: //三级页面
//				Page1 = 1;	//挂起第一页标志位
//				while(Page3)  //OLED清屏
//				{
//					OLED_Clear();
//					Page3 = 0;
//				}	
//				
//				OLED_ShowPage3();	//显示第三页面固定不动的符号和单位
//				AD_GetWaveForm(Scale1,Scale2,1); //获取波形数据，不显示，用于计算
//				if(Freq_DMACount >= Freqcumulative)	//当DMA运行次数达到设定数，执行频率和周期计算
//				{
//					Freq_Cycle=(Freq_Cumulative / Freqcumulative) * 0.5 * Scale1; //周期计算
//					Freq_Cumulative = 0;				//计数清零
//					Freq_DMACount = 0;					//计数清零
//					Freq_Freq = (1000 / Freq_Cycle);	//频率计算
//					OLED_ShowNum(2,11,Freq_Cycle,4);	//显示周期
//					OLED_ShowNum(2,16,(uint16_t)(Freq_Cycle * 10) % 10,1);	//显示周期（小数）
//				}
//				OLED_ShowNum(4,6,Freq_Freq,3);							//显示频率
//				OLED_ShowNum(4,10,(uint16_t)(Freq_Freq * 10) % 10,1);	//显示频率（小数）
//				
//				OLED_ShowNum(1,6,VoltageMax_Float,1);												//显示电压最大值
//				OLED_ShowNum(1,8,(uint16_t)(VoltageMax_Float * 100) % 100,2);                       //显示电压最大值（小数）
//				OLED_ShowNum(2,6,VoltageMin_Float,1);                                               //显示电压最小值
//				OLED_ShowNum(2,8,(uint16_t)(VoltageMin_Float * 100) % 100,2);                       //显示电压最小值（小数）
//				OLED_ShowNum(3,6,VoltageMax_Float - VoltageMin_Float,1);							//显示电压差值
//				OLED_ShowNum(3,8,(uint16_t)((VoltageMax_Float - VoltageMin_Float) * 100) % 100,2);	//显示电压差值（小数）
//			break;
///*--------------------------------------------------------------------------------*/			
//		}
//	}


	

	
}


void TIM4_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
	{
		Key_Loop();		//读取按键码
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
	}
}
