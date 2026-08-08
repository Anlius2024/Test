#include "stm32f10x.h"                  // Device header

void Timer4_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
	
	TIM_InternalClockConfig(TIM4);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;		
	TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;  //自动重装器的值 arr
	TIM_TimeBaseInitStructure.TIM_Prescaler = 7200 - 1;  //系统主时钟72Mhz预分配的值 psc
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //重复计次器的值(高级定时器才有)
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStructure);
		
	TIM_ClearFlag(TIM4, TIM_FLAG_Update);		//清除中断标志位
	TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);  //使能指定的定时器中断

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);		//NVIC优先级分组（整个系统只需要配置一次）
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM4, ENABLE);
}

void Timer2_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	TIM_InternalClockConfig(TIM2);
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;	//分频
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;	//向上计数	
	TIM_TimeBaseInitStructure.TIM_Period = 65536 - 1;  //自动重装器的值 arr
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;  //系统主时钟72Mhz预分配的值 psc
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;  //重复计次器的值(高级定时器才有)
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICFilter = 0xF;			//滤波大小
	TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;	//配置触发边沿
	TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;		//分频
	TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;	//直连
	TIM_ICInit(TIM2, &TIM_ICInitStructure);
	
	TIM_SelectInputTrigger(TIM2, TIM_TS_TI2FP2);  		//选择输入触发源通道
	TIM_SelectSlaveMode(TIM2, TIM_SlaveMode_Reset);		//选择触发后模式
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
		
	TIM_Cmd(TIM2, ENABLE);
}
/******************************************************
 *@brief 在定时器初始化之外设置自动重装寄存器的值
 *@param 自动重装的值
 *@retval 无
 ******************************************************/
void TIM_Autoreload(uint16_t Time)
{
	TIM_SetAutoreload(TIM4,Time);
}

uint32_t IC_GetFreq(void)
{
	return 1000000 / TIM_GetCapture1(TIM2);
}


/*定时器中断函数*/
/*
void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
		
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
	}
}
*/
