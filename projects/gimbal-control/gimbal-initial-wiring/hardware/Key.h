#ifndef __KEY_H
#define __KEY_H


// 按键状态枚举
typedef enum {
    KEY_IDLE = 0,        // 空闲状态
    KEY_PRESSED = 1,     // 按下状态
    KEY_RELEASED = 2,    // 释放状态
    KEY_LONG_PRESSED = 3 // 长按状态
} KeyState;

// 按键结构体
typedef struct {
    uint16_t pin;        // 按键引脚
    KeyState state;      // 按键状态
    uint32_t pressTime;  // 按下时间
    uint8_t shortPress;  // 短按标志
    uint8_t longPress;   // 长按标志
} Key;


void Key_Init(void);
void Key_Scan(Key *key);
uint8_t Key_GetEvent(Key *key);

#endif
