#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Key.h"



// 定义按键
Key key1 = {GPIO_Pin_11, KEY_IDLE, 0, 0, 0};
Key key2 = {GPIO_Pin_12, KEY_IDLE, 0, 0, 0};

/**
 * 函    数：按键初始化
 * 参    数：无
 * 返 回 值：无
 */
void Key_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE); // 开启GPIOA的时钟

    /*GPIO初始化*/
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11 | GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure); // 将PB1和PB11引脚初始化为上拉输入
}

/**
 * 函    数：按键扫描
 * 参    数：key - 按键结构体指针
 * 返 回 值：无
 */
void Key_Scan(Key *key)
{
    switch (key->state) {
        case KEY_IDLE:
            if (GPIO_ReadInputDataBit(GPIOA, key->pin) == 0) {
                key->state = KEY_PRESSED;
                key->pressTime = TIM2->CNT; // 记录按下时间
            }
            break;
        case KEY_PRESSED:
            if (GPIO_ReadInputDataBit(GPIOA, key->pin) == 1) {
                key->state = KEY_RELEASED;
                key->shortPress = 1; // 短按标志置1
            } else if ((TIM2->CNT-key->pressTime) >= 500) { // 长按时间阈值，500ms
                key->state = KEY_LONG_PRESSED;
                key->longPress = 1; // 长按标志置1
            }
            break;
        case KEY_RELEASED:
            if (GPIO_ReadInputDataBit(GPIOA, key->pin) == 0) {
                key->state = KEY_PRESSED;
                key->pressTime = TIM2->CNT; // 重新记录按下时间
            } else {
                key->state = KEY_IDLE;
            }
            break;
        case KEY_LONG_PRESSED:
            if (GPIO_ReadInputDataBit(GPIOA, key->pin) == 1) {
                key->state = KEY_IDLE;
            }
            break;
    }
}

/**
 * 函    数：获取按键事件
 * 参    数：key - 按键结构体指针
 * 返 回 值：按键事件，0：无事件，1：短按，2：长按
 */
uint8_t Key_GetEvent(Key *key)
{
    uint8_t event = 0;
    if (key->shortPress) {
        event = 1;
        key->shortPress = 0; // 清除短按标志
    } else if (key->longPress) {
        event = 2;
        key->longPress = 0; // 清除长按标志
    }
    return event;
}

/**
 * 函    数：定时器中断处理函数
 * 参    数：无
 * 返 回 值：无
 */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET) {
        // 按键扫描
        Key_Scan(&key1);
        Key_Scan(&key2);

        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}