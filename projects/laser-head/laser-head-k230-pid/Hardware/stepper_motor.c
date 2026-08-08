#include "stepper_motor.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"
#include "misc.h"
#include "PID.h"
#include "OLED.h"
#include "UART.h"

extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;

// 初始化底部电机
StepMotor MotorBottom = {
    .motorNum = 0,
    .motorSpeed = 1000,        // 默认速度 1000us = 1ms
    .motorDirection = CLOCKWISE,
    .currentStep = 0,
    .isRunning = 0,
    .stepsRemaining = 0
};

// 初始化顶部电机
StepMotor MotorTop = {
    .motorNum = 1,
    .motorSpeed = 1000,        // 默认速度 1000us = 1ms
    .motorDirection = CLOCKWISE,
    .currentStep = 0,
    .isRunning = 0,
    .stepsRemaining = 0
};

// 步进序列 (全步进)
static const uint8_t fullStepSequence[4] = {
    0x01,  // IN1 (0001)
    0x02,  // IN2 (0010)
    0x04,  // IN3 (0100)
    0x08   // IN4 (1000)
};

// 初始化GPIO和定时器
void StepperMotor_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct;
    
    // 1. 初始化GPIO
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStruct.GPIO_Pin = MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4 | MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
    GPIO_ResetBits(MOTOR_PORT, MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4);
	GPIO_ResetBits(MOTOR_PORT, MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4);

    // 2. 初始化TIM3定时器
    TIM_TimeBaseInitTypeDef timer;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    
    timer.TIM_Prescaler = 7200 - 1;          // 72MHz/7200 (100us分辨率)
    timer.TIM_Period = 1000;         // 初始周期
    timer.TIM_CounterMode = TIM_CounterMode_Up;
    timer.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &timer);
    
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
	
	// 3. 初始化TIM2定时器
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    
    timer.TIM_Prescaler = 7200 - 1;          // 72MHz/7200 (100us分辨率)
    timer.TIM_Period = 1000;         // 初始周期
    timer.TIM_CounterMode = TIM_CounterMode_Up;
    timer.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2, &timer);
    
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitStruct.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

// TIM3中断服务函数
void TIM3_IRQHandler(void) {
    if(TIM_GetITStatus(TIM3, TIM_IT_Update)) {
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
        
        if(MotorBottom.isRunning) {
            // 执行单步
            if(MotorBottom.motorDirection == CLOCKWISE) {
                MotorBottom.currentStep = (MotorBottom.currentStep + 1) % 4;
            } else {
                MotorBottom.currentStep = (MotorBottom.currentStep == 0) ? 3 : (MotorBottom.currentStep - 1);
            }
            
            // 更新线圈状态
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Bottom_PIN1, (fullStepSequence[MotorBottom.currentStep] & 0x01) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Bottom_PIN2, (fullStepSequence[MotorBottom.currentStep] & 0x02) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Bottom_PIN3, (fullStepSequence[MotorBottom.currentStep] & 0x04) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Bottom_PIN4, (fullStepSequence[MotorBottom.currentStep] & 0x08) ? Bit_SET : Bit_RESET);
            
            // 步数控制
            if(MotorBottom.stepsRemaining > 0) {
                MotorBottom.stepsRemaining--;
                if(MotorBottom.stepsRemaining == 0) {
                    StepperMotor_Stop(0);
                }
            }
        }
    }
}

// TIM2中断服务函数
void TIM2_IRQHandler(void) {
    if(TIM_GetITStatus(TIM2, TIM_IT_Update)) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        
        if(MotorTop.isRunning) {
            // 执行单步
            if(MotorTop.motorDirection == CLOCKWISE) {
                MotorTop.currentStep = (MotorTop.currentStep + 1) % 4;
            } else {
                MotorTop.currentStep = (MotorTop.currentStep == 0) ? 3 : (MotorTop.currentStep - 1);
            }
            
            // 更新线圈状态
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Top_PIN1, (fullStepSequence[MotorTop.currentStep] & 0x01) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Top_PIN2, (fullStepSequence[MotorTop.currentStep] & 0x02) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Top_PIN3, (fullStepSequence[MotorTop.currentStep] & 0x04) ? Bit_SET : Bit_RESET);
            GPIO_WriteBit(MOTOR_PORT, MOTOR_Top_PIN4, (fullStepSequence[MotorTop.currentStep] & 0x08) ? Bit_SET : Bit_RESET);
            
            // 步数控制
            if(MotorTop.stepsRemaining > 0) {
                MotorTop.stepsRemaining--;
                if(MotorTop.stepsRemaining == 0) {
                    StepperMotor_Stop(1);
                }
            }
        }
    }
}

// 设置速度 (单位us)
void StepperMotor_SetSpeed(uint8_t motorNum, uint32_t speed_us) {
	if(speed_us == 0){
		StepperMotor_Stop(motorNum);
		return ;
	}
		
	StepMotor *motor;
    if(speed_us < MIN_SPEED) speed_us = MIN_SPEED;
//    if(speed_us > MAX_SPEED) speed_us = MAX_SPEED;
	if(speed_us > MAX_SPEED) StepperMotor_Stop(motorNum);
//	speed_us = 65500;
	
	if(motorNum == 0){
		motor = &MotorBottom;
		motor->motorSpeed = speed_us;
		TIM3->ARR = speed_us;  // 动态更新定时器周期
		// 如果定时器已启用，需要手动触发更新
		if(TIM3->CR1 & TIM_CR1_CEN) {
        TIM3->EGR = TIM_EGR_UG;
		}
	}
	else if(motorNum == 1){
		motor = &MotorTop;
		motor->motorSpeed = speed_us;
		TIM2->ARR = speed_us;  // 动态更新定时器周期
		// 如果定时器已启用，需要手动触发更新
		if(TIM2->CR1 & TIM_CR1_CEN) {
        TIM2->EGR = TIM_EGR_UG;
		}
	}
}

// 设置方向
void StepperMotor_SetDirection(uint8_t motorNum, MotorDirection direction) {
	StepMotor *motor;
	if(motorNum == 0)		motor = &MotorBottom;
	else if(motorNum == 1)	motor = &MotorTop;
    motor->motorDirection = direction;
}

// 移动指定步数
void StepperMotor_Step(uint8_t motorNum, uint16_t steps) {
	StepMotor *motor;
	if(motorNum == 0)		motor = &MotorBottom, 	TIM_Cmd(TIM3, ENABLE);  // 启动定时器
	else if(motorNum == 1)	motor = &MotorTop,		TIM_Cmd(TIM2, ENABLE);  // 启动定时器
    motor->stepsRemaining = steps;
    motor->isRunning = 1;
}

// 连续旋转
void StepperMotor_RotateContinuous(uint8_t motorNum) {
	StepMotor *motor;
	if(motorNum == 0)		motor = &MotorBottom, 	TIM_Cmd(TIM3, ENABLE);  // 启动定时器
	else if(motorNum == 1)	motor = &MotorTop,		TIM_Cmd(TIM2, ENABLE);  // 启动定时器
    motor->stepsRemaining = 0;  // 0表示无限旋转
    motor->isRunning = 1;
}

// 停止电机
void StepperMotor_Stop(uint8_t motorNum) {
	StepMotor *motor;

	if(motorNum == 0){
		motor = &MotorBottom;
		motor->isRunning = 0;
		TIM_Cmd(TIM3, DISABLE);
		GPIO_ResetBits(MOTOR_PORT, MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4);
	}
	else if(motorNum == 1){
		motor = &MotorTop;
		motor->isRunning = 0;
		TIM_Cmd(TIM2, DISABLE);
		GPIO_ResetBits(MOTOR_PORT, MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4);
	}
}

// 检查是否运行
uint8_t StepperMotor_IsRunning(uint8_t motorNum) {
    if(motorNum == 0)		return MotorBottom.isRunning;
	else if(motorNum == 1)	return MotorTop.isRunning;
	return 0;
}


void StepperMotor_Set(uint8_t motorNum, int32_t us, uint16_t steps)
{
	StepMotor *motor;
	if(motorNum == 0){
		motor = &MotorBottom;
		if(us < 0){
			StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
			StepperMotor_SetSpeed(0, -us);
		}else{
			StepperMotor_SetDirection(0, CLOCKWISE);
			StepperMotor_SetSpeed(0, us);
		}
		if(steps == 0)	StepperMotor_RotateContinuous(0);
		else			StepperMotor_Step(0, steps);
	}
	else if(motorNum == 1){
		motor = &MotorTop;
		if(us < 0){
			StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
			StepperMotor_SetSpeed(1, -us);
		}else{
			StepperMotor_SetDirection(1, CLOCKWISE);
			StepperMotor_SetSpeed(1, us);
		}
		if(steps == 0)	StepperMotor_RotateContinuous(1);
		else			StepperMotor_Step(1, steps);
	}
}



//2.5-20Hz 用频率映射周期	Hz = 72000000 / 7200 / load
void step_motor_SetHz(uint8_t motorNum, float Hz)
{
	
    uint32_t load_value = 4000;
//	Hz = 20;
    if(Hz < 0){
		Hz = -Hz;
	}   	
	if(Hz > MAX_Hz){
		Hz = MAX_Hz;		//限制最快速度
		load_value = (uint32_t)(72000000 / 7200 / Hz);
	}
    if(Hz < MIN_Hz){		//速度太慢直接停止
		Hz = MIN_Hz;
		load_value = (uint32_t)(72000000 / 7200 / Hz);
	}
    
	OLED_ShowNum(4, 1, load_value, 5);
	
	StepperMotor_SetSpeed(motorNum, load_value);
}

//计算xy方向的pid output并加载到步进电机速度控制
void step_motor_PidControl(){
//	UART_K230_DataHandle();
    PID_Calculate(stepbottom, -x_error);	//修正旋转方向
    PID_Calculate(steptop, -y_error);		//修正旋转方向
	//设置速度
//	stepbottom->output = 20;
//	steptop->output	= 0;
    step_motor_SetHz(0, stepbottom->output);
    step_motor_SetHz(1, steptop->output);
//	x_error = 100;
	//设置方向
	if(x_error > 0)		StepperMotor_SetDirection(0, CLOCKWISE);
	else				StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
	if(y_error > 0)		StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
	else				StepperMotor_SetDirection(1, CLOCKWISE);
	StepperMotor_RotateContinuous(0);
	StepperMotor_RotateContinuous(1);
	//死区检测
	if(x_error > -dead_line && x_error < dead_line)	StepperMotor_Stop(0);
	if(y_error > -dead_line && y_error < dead_line)	StepperMotor_Stop(1);

}

uint8_t step_motor_dead(){
	if(x_error > -dead_line && x_error < dead_line && y_error > -dead_line && y_error < dead_line)	return 1;
	return 0;
}

//void step_motor_AngleControl(){
//	int32_t pox_error, poy_error;
//	int32_t x_Hz=0, y_Hz=0;	//如果为0，直接停止
//	float Angle, poAngle;	//tan值
//	
//	
//	if(step_motor_dead()){	//如果到了死区
//		StepperMotor_Stop(0);
//		StepperMotor_Stop(1);
//		return;
//	}
//	
//	pox_error = (x_error>0)?x_error:-x_error;
//	poy_error = (y_error>0)?y_error:-y_error;
//	if(pox_error > poy_error){	//如果x方向误差更大
//		x_Hz = Base_Hz;
//		if(y_error > -dead_line && y_error < dead_line){	//y方向死区
//			y_Hz = 0;
//		}else{
//			y_Hz = Base_Hz * (poy_error / pox_error);
//		}
//		
//		
//	}else{						//如果y方向误差更大
//		y_Hz = Base_Hz;
//		if(x_error > -dead_line && x_error < dead_line){	//x方向死区
//			x_Hz = 0;
//		}else{
//			x_Hz = Base_Hz * (pox_error / poy_error);
//		}
//	}
//	

//	
//	
//	//设置速度
//	step_motor_SetHz(0, x_Hz);
//	step_motor_SetHz(1, y_Hz);
//	//设置方向
//	if(x_error > 0)		StepperMotor_SetDirection(0, CLOCKWISE);
//	else				StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
//	if(y_error > 0)		StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
//	else				StepperMotor_SetDirection(1, CLOCKWISE);
//	StepperMotor_RotateContinuous(0);
//	StepperMotor_RotateContinuous(1);
//	
//}

void step_move_const_steps(){
	if(x_error > dead_line){
		StepperMotor_Set(0, 500, 5);
	}else if(x_error < -dead_line){
		StepperMotor_Set(0, -500, 5);
	}
	if(y_error > dead_line){
		StepperMotor_Set(1, -500, 5);
	}else if(y_error < -dead_line){
		StepperMotor_Set(1, 500, 5);
	}
}

