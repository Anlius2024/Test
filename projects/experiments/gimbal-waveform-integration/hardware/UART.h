#ifndef __UART_H__
#define __UART_H__



void Serial_SendString(char *String);
void UART_K230_Init();
void UART_K230_DataHandle();
void UART_K230_SendCurve(uint16_t Curve_Points[][2], uint8_t len);



#endif