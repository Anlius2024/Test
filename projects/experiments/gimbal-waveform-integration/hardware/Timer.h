#ifndef __TIMER_H
#define __TIMER_H

void TIM_Autoreload(uint16_t Time);
void Timer4_Init(void);
void Timer3_Init(void);
uint32_t IC_GetFreq(void);
#endif
