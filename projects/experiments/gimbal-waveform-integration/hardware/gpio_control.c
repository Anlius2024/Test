#include "gpio_control.h"

/**
  * @brief  初始化 GPIO 端口
  * @param  无
  * @retval 无
  */
void GPIO_Control_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能 GPIO 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);

    // 配置继电器引脚
    GPIO_InitStructure.GPIO_Pin = RELAY_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 输出速度
    GPIO_Init(RELAY_GPIO_PORT, &GPIO_InitStructure);

    // 配置 LED 引脚
    GPIO_InitStructure.GPIO_Pin = LED_GPIO_PIN;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);
	
		// 配置 BUZZ 引脚
    GPIO_InitStructure.GPIO_Pin = BUZZ_GPIO_PIN;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    // 初始状态：关闭继电器和 LED
    GPIO_Control_Off(RELAY_GPIO_PORT, RELAY_GPIO_PIN);
    GPIO_Control_Off(LED_GPIO_PORT, LED_GPIO_PIN);
		GPIO_Control_Off(BUZZ_GPIO_PORT, BUZZ_GPIO_PIN);
}

/**
  * @brief  打开设备
  * @param  GPIOx: GPIO 端口（如 GPIOB, GPIOC 等）
  * @param  GPIO_Pin: GPIO 引脚（如 GPIO_Pin_5, GPIO_Pin_13 等）
  * @retval 无
  */
void GPIO_Control_On(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
    GPIO_SetBits(GPIOx, GPIO_Pin); // 设置引脚为高电平
}

/**
  * @brief  关闭设备
  * @param  GPIOx: GPIO 端口（如 GPIOB, GPIOC 等）
  * @param  GPIO_Pin: GPIO 引脚（如 GPIO_Pin_5, GPIO_Pin_13 等）
  * @retval 无
  */
void GPIO_Control_Off(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
    GPIO_ResetBits(GPIOx, GPIO_Pin); // 设置引脚为低电平
}

/**
  * @brief  切换设备状态
  * @param  GPIOx: GPIO 端口（如 GPIOB, GPIOC 等）
  * @param  GPIO_Pin: GPIO 引脚（如 GPIO_Pin_5, GPIO_Pin_13 等）
  * @retval 无
  */
void GPIO_Control_Toggle(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
    if (GPIO_ReadOutputDataBit(GPIOx, GPIO_Pin) == Bit_SET) {
        GPIO_ResetBits(GPIOx, GPIO_Pin); // 如果当前为高电平，则设置为低电平
    } else {
        GPIO_SetBits(GPIOx, GPIO_Pin); // 如果当前为低电平，则设置为高电平
    }
}
