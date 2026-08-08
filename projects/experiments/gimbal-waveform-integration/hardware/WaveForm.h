#ifndef __WaveForm_H
#define __WaveForm_H

void AD_GetWaveForm(uint8_t X,uint8_t Y,uint8_t P);
void AD_Clear(void);
uint8_t Get_Trigger(uint8_t Value);
void Get_YCoordinate(void);
void OLED_ShowADWaveForm(uint16_t TG);
void OLED_ShowPage1(uint8_t m);
void OLED_ShowPage2(uint16_t TG);
void OLED_ShowPage3(void);
void WaveForm_Clear(void);
extern uint32_t ADValue[2000];
extern uint32_t WaveForm[200];
extern uint32_t YCoordinate[1500];
float Freq(void);
uint32_t AD_GetvalueMax(void);
uint32_t AD_GetvalueMin(void);
uint8_t Get_Triggervoltage(uint8_t Value);

#endif
