#ifndef __GPIO_CONTROL_H
#define __GPIO_CONTROL_H

#include "stm32f10x.h" // 包含 STM32 标准库头文件

// 定义端口和引脚
#define RELAY_GPIO_PORT GPIOB
#define RELAY_GPIO_PIN  GPIO_Pin_15

#define LED_GPIO_PORT   GPIOA
#define LED_GPIO_PIN    GPIO_Pin_9

#define BUZZ_GPIO_PORT   GPIOA
#define BUZZ_GPIO_PIN    GPIO_Pin_10

// 函数声明
void GPIO_Control_Init(void); // 初始化 GPIO
void GPIO_Control_On(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin); // 打开设备
void GPIO_Control_Off(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin); // 关闭设备
void GPIO_Control_Toggle(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin); // 切换设备状态

#endif // __GPIO_CONTROL_H

