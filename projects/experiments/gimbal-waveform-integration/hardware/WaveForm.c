#include "stm32f10x.h"
#include "OLED.h"
#include "AD.h"

#include <stdlib.h>

#define ADQ 3000
#define WFQ 200

uint32_t ADValue[ADQ];
uint16_t WaveForm[WFQ];
uint8_t XMove;

/*************************************
 *@brief AD数组清空	
 *@param 无
 *@retval 无
 *************************************/
void AD_Clear(void)
{
	uint16_t Count=0;
	for(Count=0;Count<ADQ;Count++)
	{
		ADValue[Count]=0;
	}
}

/*************************************
 *@brief 获取AD值最大值	
 *@param 无
 *@retval AD最大值
 *************************************/
uint32_t AD_GetvalueMax(void)
{
	uint32_t max=0,max1=0,max2=0,Count=0;
	max=ADValue[0];
	for(Count=0;Count<ADQ;Count++)
	{
		if(max<=ADValue[Count])
		{
			max=ADValue[Count];
		}
	}
	max1=max>>16;
	max2=max&0x0fff;
	if(max1>max2)
		return max1;
	else
		return max2;
}

/*************************************
 *@brief 获取AD值最小值	
 *@param 无
 *@retval AD最小值
 *************************************/
uint32_t AD_GetvalueMin(void)
{
	uint32_t min=0,min1=0,min2=0,Count=0;
	min=ADValue[0];
	for(Count=0;Count<ADQ;Count++)
	{
		if(min>=ADValue[Count])
		{
			min=ADValue[Count];
		}
	}
	min1=min>>16;
	min2=min&0x0fff;
	if(min1>min2)
		return min2;
	else
		return min1;
}


/************************************************
 *@brief 获取波形边沿触发点
 *@param 触发值（按屏幕像素点算）
 *@retval 边沿在数组中的下标位
 ************************************************/
uint8_t Get_Triggervoltage(uint8_t Value)
{
	uint16_t Trigger=0,Trigger_Count=0,Trigger_Count1=0,Trigger_Count2=0;
	Trigger_Count=3;
	while(Trigger_Count<WFQ)
	{
		Trigger_Count++;
		Trigger_Count1=Trigger_Count+3;
		Trigger_Count2=Trigger_Count-3;
		if(Value==0 && WaveForm[Trigger_Count]==Value && WaveForm[Trigger_Count1]>=Value+3)	//检测下降沿
		{
			Trigger=Trigger_Count;	
			break;
		}
		else if(Value!=0 && WaveForm[Trigger_Count]==Value && WaveForm[Trigger_Count2]<=Value-3)	//检测下降沿
		{
			Trigger=Trigger_Count;
			break;				
		}
	}
	return Trigger;
}

/************************************
 *@brief 从AD值里获取数据并同时计算转型成波形数据，并同时调节X,Y区间缩放
 *@param 缩放比例，Y取值范围1-10,X取值1-20，第三个参数取值1或2，取决于在哪个页面显示波形
 *@retval 无
 ************************************/
void AD_GetWaveForm(uint8_t X,uint8_t Y,uint8_t P)
{
	uint16_t Scale_Count=0,S=0,T1=0,T2=0,T3=0,T4=0;
	if(P==1)
	{
		S=(86/Y);
	}
	else if(P>=2)
	{
		S=(64/Y);
	}
	if(X==1)
	{
		for(Scale_Count=0;Scale_Count<WFQ/2;Scale_Count++)
		{
			T1=(ADValue[Scale_Count]>>16)/S;
			if(T1>63)
				T1=63;
			WaveForm[Scale_Count*2]=T1;
			T2=(ADValue[Scale_Count]&0x0fff)/S;
			if(T2>63)
				T2=63;
			WaveForm[Scale_Count*2+1]=T2;
		}
	}
	else if(X>1)
	{
		for(Scale_Count=0;Scale_Count<=WFQ;Scale_Count++)
		{
			T3=(Scale_Count*X)/2;
			T4=T3%2;
			if(T4==0)
			{
				T1=(ADValue[T3]>>16)/S;
				if(T1>=63)
					T1=63;
				WaveForm[Scale_Count]=T1;
			}
			if(T4==1)
			{
				T1=(ADValue[T3]&0X0fff)/S;
				if(T1>=63)
					T1=63;
				WaveForm[Scale_Count]=T1;
			}
				
		}
	}
}

/************************************
 *@brief 计算波形频率（周期）
 *@param 无	
 *@retval 波形频率（周期）
 ************************************/
float Freq(void)
{
	uint32_t Freq_Flag1=0,Freq_Flag2=0,Freq_C1=0,Freq_C2=0,Freq_Flag3=0;
	Freq_Flag3=AD_GetvalueMin();
	for(Freq_C1=WFQ/2;Freq_C1<=WFQ;Freq_C1++)
	{
		if(WaveForm[Freq_C1]>Freq_Flag3 && WaveForm[Freq_C1-1]<=Freq_Flag3)
		{
			Freq_Flag1=Freq_C1;
			break;
		}
	}
	
	for(Freq_C2=(WFQ/2)-1;Freq_C2>=1;Freq_C2--)
	{
		if(WaveForm[Freq_C2]>Freq_Flag3 && WaveForm[Freq_C2-1]<=Freq_Flag3)
		{
			Freq_Flag2=Freq_C2;
			break;
		}
	}
	return Freq_Flag1-Freq_Flag2;
}

/************************************
 *@brief OLED在显存数组上显示波形
 *@param 波形起始点位
 *@retval 无
 ************************************/
void OLED_ShowADWaveForm(uint16_t TG)
{
	
	for(XMove=1;XMove<100;XMove++)
	{
		OLED_DrawLine(XMove-1,63-WaveForm[TG+XMove-1],XMove,63-WaveForm[TG+XMove]);
	}
	
	OLED_DrawLine(0,16,99,16);	//边框
	OLED_DrawLine(99,16,99,64); //边框
	
	OLED_WaveFormRefresh();
	OLED_CacheClear();
}

/************************************
 *@brief 显示第一页固定符号
 *@param 无
 *@retval 无
 ************************************/
void OLED_ShowPage1(uint8_t m)
{
	OLED_ShowString(1,2, ".");
	OLED_ShowString(1,4,"-");
	OLED_ShowString(1,8,"V");
	OLED_ShowString(1,9," ");
	OLED_ShowString(1,6,".");
	OLED_ShowString(1,13,".");
	OLED_ShowString(1,15, "us");
	if(m==1)
	{
		OLED_ShowString(4,14,"Run");
	}
	else
	{
		OLED_ShowString(4,14,"OFF");
	}
}

/************************************
 *@brief OLED第二页全屏刷新
 *@param 无
 *@retval 无
 ************************************/
void OLED_ShowPage2(uint16_t TG)
{
	OLED_DrawLine2(42,0,42,63);		//虚线
	OLED_DrawLine2(84,0,84,63);		//虚线
	OLED_DrawLine2(0,21,127,21);	//虚线
	OLED_DrawLine2(0,42,127,42);	//虚线
	
	for(XMove=1;XMove<=127;XMove++)
	{
		OLED_DrawLine(XMove-1,63-WaveForm[TG+XMove-1],XMove,63-WaveForm[TG+XMove]);
	}	
	
	OLED_Refresh();
	OLED_CacheClear();
}
/************************************
 *@brief 显示第三页固定符号
 *@param 无
 *@retval 无
 ************************************/
void OLED_ShowPage3(void)
{
	OLED_ShowString(1,1, "Vmax");
	OLED_ShowString(1,5, ":");
	OLED_ShowString(1,7, ".");
	OLED_ShowString(1,11, "Cycle:");
	OLED_ShowString(2,1, "Vmin");
	OLED_ShowString(2,5, ":");
	OLED_ShowString(2,7, ".");
	OLED_ShowString(2,15, ".");
	OLED_ShowString(3,1, "Vamp");
	OLED_ShowString(3,5, ":");
	OLED_ShowString(3,7, ".");
	OLED_ShowString(3,15, "us");
	OLED_ShowString(4,1, "Freq:");
	OLED_ShowString(4,9, ".");
	OLED_ShowString(4,11, "Khz");
}

//#define WFQ 200  // 波形数据长度
#define X_MIN 	0.0f  // 云台X轴最小角度
#define X_MAX  	100.0f  // 云台X轴最大角度
#define Y_MIN 	0.0f  // 云台Y轴最小角度
#define Y_MAX  	100.0f  // 云台Y轴最大角度


void **WaveFormToCoordinates(uint16_t **pathPoints, uint16_t *waveData, uint16_t length, uint16_t yMin, uint16_t yMax) {
	
    float xStep = (X_MAX - X_MIN) / (float)(length - 1);  // X轴步长
    
    for (uint16_t i = 0; i < length; i++) {
        // 1. 计算X坐标：将数组索引映射到X轴角度范围
        pathPoints[i][0] = X_MIN + i * xStep;
        
        // 2. 计算Y坐标：将波形Y值映射到云台Y轴角度范围
        // 注意：通常需要反转Y轴方向（数学坐标系与物理坐标系的Y轴方向相反）
        float normalizedY = (float)(waveData[i] - yMin) / (float)(yMax - yMin);
        pathPoints[i][1] = Y_MAX - normalizedY * (Y_MAX - Y_MIN);  // 反转Y轴方向
        
        // 3. 边界检查（防止超出云台物理范围）
        if (pathPoints[i][0] < X_MIN) pathPoints[i][0] = X_MIN;
        if (pathPoints[i][0] > X_MAX) pathPoints[i][0] = X_MAX;
        if (pathPoints[i][1] < Y_MIN) pathPoints[i][1] = Y_MIN;
        if (pathPoints[i][1] > Y_MAX) pathPoints[i][1] = Y_MAX;
    }

}
