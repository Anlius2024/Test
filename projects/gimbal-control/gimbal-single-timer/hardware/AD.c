#include "stm32f10x.h"                  // Device header
#include "WaveForm.h"

/*ADC初始化*/
void AD_Init(void)
{
	/*开启APB2时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
	
	/*配置ADC时钟分频*/
	RCC_ADCCLKConfig(RCC_PCLK2_Div4);		//主时钟为72Mhz，ADC需要14Mhz以下才能工作
											//此处因为把主频更改为了56Mhz，所以4分频刚好14Mhz
	
	/*开启GPIO*/
	GPIO_InitTypeDef GPIO_Initstructure;
	GPIO_Initstructure.GPIO_Mode = GPIO_Mode_AIN;		//AIN模式为ADC专属输入模式
	GPIO_Initstructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_Initstructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_Initstructure);
	
	/*配置ADC通道为规则组与ADC转换速度*/
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_1Cycles5);
	ADC_RegularChannelConfig(ADC2, ADC_Channel_0, 1, ADC_SampleTime_1Cycles5);
	//第二个参数配置ADC的输入通道（GPIO口），第三个参数配置此通道在组里的序列，第四个参数配置AD采样的时间
	//采样时间硬件固定12.5个晶振周期，加上参数1.5个周期，共14个周期。
	//72Mhz主频6分频下为12Mhz，则一个晶振周期为12M分之一微秒，14个周期则12M分之14微秒，约1.16微秒
	//则单个AD采样频率为1秒除以1.16微秒，约862.6Khz(再加上其他因素的影响，可能还会更小一点)
	
	/*ADC1各配置初始化*/
	ADC_InitTypeDef ADC_InitStructture;
	ADC_InitStructture.ADC_ContinuousConvMode = ENABLE;		//是否为连续模式		
	ADC_InitStructture.ADC_DataAlign = ADC_DataAlign_Right;		//数据对齐，右对齐
	ADC_InitStructture.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	//ADC触发模式
	ADC_InitStructture.ADC_Mode = ADC_Mode_FastInterl;			//ADC模式为快速交替**************************************************
	ADC_InitStructture.ADC_NbrOfChannel = 1;
	ADC_InitStructture.ADC_ScanConvMode = DISABLE;				//ADC扫描模式（多通道），DISABLE则为否（非扫描，单通道）
	ADC_Init(ADC1, &ADC_InitStructture);

	/*ADC2各配置初始化*/
	ADC_InitTypeDef ADC_InitStructture2;
	ADC_InitStructture2.ADC_ContinuousConvMode = ENABLE;		//是否为连续模式		
	ADC_InitStructture2.ADC_DataAlign = ADC_DataAlign_Right;		//数据对齐，右对齐
	ADC_InitStructture2.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	//ADC触发模式
	ADC_InitStructture2.ADC_Mode = ADC_Mode_FastInterl;			//ADC模式为快速交替
	ADC_InitStructture2.ADC_NbrOfChannel = 1;
	ADC_InitStructture2.ADC_ScanConvMode = DISABLE;				//ADC扫描模式（多通道），DISABLE则为否（非扫描，单通道）
	ADC_Init(ADC2, &ADC_InitStructture2);

	DMA_InitTypeDef DMA_InitStructure;
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;			//源地址
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Word;		//传输尺度
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;		//源地址是否自增
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)ADValue;				//目标地址
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Word;		//传输尺度
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;					//目标地址是否自增
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;						//指定外设是源还是目标（传输方向）
	DMA_InitStructure.DMA_BufferSize = 3000;									//传输次数
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;							//传输模式（循环或单次）
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;							//硬件触发
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;					//传输优先级
	DMA_Init(DMA1_Channel1, &DMA_InitStructure);

	/*开启DMA*/
	DMA_Cmd(DMA1_Channel1, ENABLE);
	/*开启ADC_DMA*/
	ADC_DMACmd(ADC1, ENABLE);
	/*开启ADC*/
	ADC_Cmd(ADC1,ENABLE);
	ADC_Cmd(ADC2,ENABLE);
	
	

	/*使能ADC外部触发*/
	ADC_ExternalTrigConvCmd(ADC2,ENABLE);
	
	/*软件触发ADC开始转换*/
//	ADC_SoftwareStartConvCmd(ADC1, ENABLE);	
	
	/*ADC校准（固定配置）*/	
//	ADC_ResetCalibration(ADC1);
//	while (ADC_GetResetCalibrationStatus(ADC1));
//	ADC_StartCalibration(ADC1);
//	while (ADC_GetCalibrationStatus(ADC1));

//	ADC_ResetCalibration(ADC2);
//	while (ADC_GetResetCalibrationStatus(ADC2));
//	ADC_StartCalibration(ADC2);
//	while (ADC_GetCalibrationStatus(ADC2));
	
	
	/*NVIC分组*/
//	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	/*配置NVIC*/
//	NVIC_InitTypeDef NVIC_InitStructure;
//	NVIC_InitStructure.NVIC_IRQChannel = ADC1_2_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//	NVIC_Init(&NVIC_InitStructure);
}

void ADC_WatchdogInit()
{
	/*设置AD看门狗高低阈值*/
	ADC_AnalogWatchdogThresholdsConfig(ADC1,0x000,0x000);
	/*使能全体规则组/注入组的看门狗*/
	ADC_AnalogWatchdogCmd(ADC1,ADC_AnalogWatchdog_AllRegAllInjecEnable);	
	/*开启看门狗*/
	ADC_ITConfig(ADC1, ADC_IT_AWD, ENABLE);
}

/*获取AD值*/
uint16_t AD_Getvalue(void)
{
	/*软件触发ADC转换*/
	//ADC_SoftwareStartConvCmd(ADC1, ENABLE);			
	/*获取ADC转换完成标志位*/
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);		
	return ADC_GetConversionValue(ADC1);		//返回AD转换值（0-4095）
}

/*重新开始DMA传输*/
void ADCDMA_Start(void)
{
	DMA_Cmd(DMA1_Channel1, DISABLE);
	DMA_SetCurrDataCounter(DMA1_Channel1, 3000);
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);	
	DMA_Cmd(DMA1_Channel1, ENABLE);
}

/*ADC看门狗中断函数*/
void ADC1_2_IRQHandler(void)
{
	/*判断中断标志位是否挂起*/
    if (ADC_GetITStatus(ADC1, ADC_IT_AWD)==SET)	
    {  	
							
		/*清空中断标志位*/
        ADC_ClearITPendingBit(ADC1, ADC_IT_AWD);	
    }
}

