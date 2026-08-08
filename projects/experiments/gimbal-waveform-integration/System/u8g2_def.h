#ifndef __U8G2DEF__
#define __U8G2DEF__

void RCC_Configuration(void);   
    
void SysConfiguration(void);

uint8_t u8g2_gpio_and_delay_stm32(U8X8_UNUSED u8x8_t *u8x8, U8X8_UNUSED uint8_t msg, U8X8_UNUSED uint8_t arg_int, U8X8_UNUSED void *arg_ptr);

void u8g2_Init(void);

void UI_Main_Display();




#endif