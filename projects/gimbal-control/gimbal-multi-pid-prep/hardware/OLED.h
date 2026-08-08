#ifndef __OLED_H
#define __OLED_H

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_SetCursor(uint8_t Y, uint8_t X);
void OLED_WriteData(uint8_t Data);
void OLED_ShowUI(void);

void OLED_DrawPoint(uint16_t x, uint16_t y);
void OLED_DrawLine(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1);
void OLED_DrawLine2(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1);
void OLED_Cursor(uint8_t x);
void OLED_CursorRefresh(void);
void OLED_CacheClear(void);
void OLED_Refresh(void);
void OLED_WaveFormRefresh(void);

#endif
