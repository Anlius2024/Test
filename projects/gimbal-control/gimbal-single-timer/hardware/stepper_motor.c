#include "stepper_motor.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_tim.h"
#include "misc.h"
#include "PID.h"
#include "OLED.h"
#include "delay.h"

extern int32_t x_error, y_error;
extern PIDController *stepbottom, *steptop;
int16_t TIM3_count = 0;
extern uint8_t rotating;

extern float Yaw, Pitch;
float cur_yaw=0, cur_pitch=0;
uint8_t initial_angle = 0;
float rotate_yaw_err=0, rotate_pitch_err=0;


// 初始化底部电机
StepMotor MotorBottom = {
    .motorNum = 0,
    .motorSpeed = 1000,        // 默认速度 1000us = 1ms
    .motorDirection = CLOCKWISE,
    .currentStep = 0,
    .isRunning = 0,
    .stepsRemaining = 0,
	.count = 1
};

// 初始化顶部电机
StepMotor MotorTop = {
    .motorNum = 1,
    .motorSpeed = 1000,        // 默认速度 1000us = 1ms
    .motorDirection = CLOCKWISE,
    .currentStep = 0,
    .isRunning = 0,
    .stepsRemaining = 0,
	.count = 1
};

// 步进序列 (全步进)
static const uint8_t fullStepSequence[4] = {
    0x03,  // IN1 (0011)
    0x06,  // IN2 (0110)
    0x0c,  // IN3 (1100)
    0x09   // IN4 (1001)
};

// 初始化GPIO和定时器
void StepperMotor_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct;
    
    // 1. 初始化GPIO
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStruct.GPIO_Pin = MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_Bottom_PORT, &GPIO_InitStruct);
    GPIO_ResetBits(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4);
	
	GPIO_InitStruct.GPIO_Pin = MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_Top_PORT, &GPIO_InitStruct);
    GPIO_ResetBits(MOTOR_Top_PORT, MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4);
	


    // 2. 初始化TIM3定时器
    TIM_TimeBaseInitTypeDef timer;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    
    timer.TIM_Prescaler = 72 - 1;          // 72MHz/7200 (100us分辨率)
    timer.TIM_Period = 100 - 1;         // 初始周期为0.1ms
    timer.TIM_CounterMode = TIM_CounterMode_Up;
    timer.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &timer);
	TIM_Cmd(TIM3, ENABLE);
    
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
	
}

// TIM3中断服务函数
void TIM3_IRQHandler(void) {
    if(TIM_GetITStatus(TIM3, TIM_IT_Update)) {
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
		
		TIM3_count = (TIM3_count + 1) % 65535;
		
		if(MotorBottom.count != 0 && (TIM3_count % MotorBottom.count) == 0){	//如果当前电机计数值为0则停止
			if(MotorBottom.isRunning) {
				// 执行单步
				if(MotorBottom.motorDirection == CLOCKWISE) {
					MotorBottom.currentStep = (MotorBottom.currentStep + 1) % 4;
				} else {
					MotorBottom.currentStep = (MotorBottom.currentStep == 0) ? 3 : (MotorBottom.currentStep - 1);
				}
			
				// 更新线圈状态
				GPIO_WriteBit(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN1, (fullStepSequence[MotorBottom.currentStep] & 0x01) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN2, (fullStepSequence[MotorBottom.currentStep] & 0x02) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN3, (fullStepSequence[MotorBottom.currentStep] & 0x04) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN4, (fullStepSequence[MotorBottom.currentStep] & 0x08) ? Bit_SET : Bit_RESET);
			
				// 步数控制
				if(MotorBottom.stepsRemaining > 0) {
					MotorBottom.stepsRemaining--;
					if(MotorBottom.stepsRemaining == 0) {
						StepperMotor_Stop(0);
					}
				}
			}
		}
        
		if(MotorTop.count != 0 && TIM3_count % MotorTop.count == 0){
			if(MotorTop.isRunning) {
				// 执行单步
				if(MotorTop.motorDirection == CLOCKWISE) {
					MotorTop.currentStep = (MotorTop.currentStep + 1) % 4;
				} else {
					MotorTop.currentStep = (MotorTop.currentStep == 0) ? 3 : (MotorTop.currentStep - 1);
				}
				
				// 更新线圈状态
				GPIO_WriteBit(MOTOR_Top_PORT, MOTOR_Top_PIN1, (fullStepSequence[MotorTop.currentStep] & 0x01) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Top_PORT, MOTOR_Top_PIN2, (fullStepSequence[MotorTop.currentStep] & 0x02) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Top_PORT, MOTOR_Top_PIN3, (fullStepSequence[MotorTop.currentStep] & 0x04) ? Bit_SET : Bit_RESET);
				GPIO_WriteBit(MOTOR_Top_PORT, MOTOR_Top_PIN4, (fullStepSequence[MotorTop.currentStep] & 0x08) ? Bit_SET : Bit_RESET);
				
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
	if(motorNum == 0)		motor = &MotorBottom;
	else if(motorNum == 1)	motor = &MotorTop;
    motor->stepsRemaining = steps;
    motor->isRunning = 1;
}

// 连续旋转
void StepperMotor_RotateContinuous(uint8_t motorNum) {
	StepMotor *motor;
	if(motorNum == 0)		motor = &MotorBottom;
	else if(motorNum == 1)	motor = &MotorTop;
    motor->stepsRemaining = 0;  // 0表示无限旋转
    motor->isRunning = 1;
}

// 停止电机
void StepperMotor_Stop(uint8_t motorNum) {
	StepMotor *motor;

	if(motorNum == 0){
		motor = &MotorBottom;
		motor->isRunning = 0;
		motor->count = 0;
		GPIO_ResetBits(MOTOR_Bottom_PORT, MOTOR_Bottom_PIN1 | MOTOR_Bottom_PIN2 | MOTOR_Bottom_PIN3 | MOTOR_Bottom_PIN4);
	}
	else if(motorNum == 1){
		motor = &MotorTop;
		motor->isRunning = 0;
		motor->count = 0;
		GPIO_ResetBits(MOTOR_Top_PORT, MOTOR_Top_PIN1 | MOTOR_Top_PIN2 | MOTOR_Top_PIN3 | MOTOR_Top_PIN4);
	}
}

// 检查是否运行
uint8_t StepperMotor_IsRunning(uint8_t motorNum) {
    if(motorNum == 0)		return MotorBottom.isRunning;
	else if(motorNum == 1)	return MotorTop.isRunning;
	return 0;
}


//用频率映射count	Hz = 1 / 0.0001(定时器周期) / count
void step_motor_SetHz(uint8_t motorNum, float Hz)
{
    uint16_t load_value = MAX_COUNT;
	StepMotor *motor;
	if(motorNum == 0)		motor = &MotorBottom;
	else if(motorNum == 1)	motor = &MotorTop;
	
//	Hz = 20;
    if(Hz < 0){
		Hz = -Hz;
	}   	
	if(Hz > MAX_Hz){
		Hz = MAX_Hz;		//限制最快速度
	}
    if(Hz < MIN_Hz){		//限制最慢速度
		Hz = MIN_Hz;
	}
	
    load_value = (uint16_t)(1000 / Hz);
	motor->count = load_value;
	if(motorNum == 0)	OLED_ShowSignedNum(4, 1, Hz, 5);
	else				OLED_ShowSignedNum(4, 8, Hz, 5);
	
}

//计算xy方向的pid output并加载到步进电机速度控制
void step_motor_PidControl(){
//	UART_K230_DataHandle();
//	x_error = 30;
	if(rotating == 0){
			//PID计算
		PID_Calculate(stepbottom, -x_error);	//修正旋转方向
		PID_Calculate(steptop, -y_error);		//修正旋转方向
		//停止电机
	//	StepperMotor_Stop(0);
	//	StepperMotor_Stop(1);
		//设置速度
		step_motor_SetHz(0, stepbottom->output);
		step_motor_SetHz(1, steptop->output);
		//设置方向
		if(x_error > 0)		StepperMotor_SetDirection(0, CLOCKWISE);
		else				StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
		if(y_error > 0)		StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
		else				StepperMotor_SetDirection(1, CLOCKWISE);

		//死区检测
		if(x_error > -dead_line && x_error < dead_line){
			StepperMotor_Stop(0);
		}
		else{
			StepperMotor_RotateContinuous(0);
		}	
		if(y_error > -dead_line && y_error < dead_line){
			StepperMotor_Stop(1);
		}
		else{
			StepperMotor_RotateContinuous(1);
		}
	}
	else{
		if(initial_angle == 1){
			initial_angle = 0;
			cur_yaw = Yaw;
			cur_pitch = Pitch;
		}
		rotate_yaw_err = Yaw - cur_yaw;
		rotate_pitch_err = Pitch - cur_pitch;
		step_motor_yaw_control(rotate_yaw_err, rotate_pitch_err);
	}
}


//控制电机转到正对靶面的角度
//yaw大于0时表示发生了向左偏转，此时需要向右回正，CLOCKWISE实际上是逆时针转，90度对应512步
//Pitch大于0时表示发生了向下偏转，此时需要向上回正，
//纠正因为倒置产生的正方向变化
void step_motor_yaw_control(float yaw, float pitch){
	uint16_t steps_to_go = 0;
	//yaw
	MotorBottom.count = 19;
	if(yaw < 0){
		yaw = -yaw;
		StepperMotor_SetDirection(0, CLOCKWISE);
	}else{
		StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
	}
	steps_to_go = (uint16_t)(yaw * 512.0f / 90.0f);
	if(steps_to_go != 0){
		StepperMotor_Step(0, steps_to_go);
	}
	//pitch
	MotorTop.count = 23;
	if(pitch < 0){
		pitch = -pitch;
		StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
	}else{
		StepperMotor_SetDirection(1, CLOCKWISE);
	}
	steps_to_go = (uint16_t)(pitch * 512.0f / 90.0f);
	if(steps_to_go != 0){
		StepperMotor_Step(1, steps_to_go);
	}
	
	
}


//右上
void step_motor_A_draw(){
	StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
	StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
	MotorBottom.count = 30;
	MotorTop.count = 30;
	//共30步
	StepperMotor_Step(0, 60);	//512对应顺时针转90度，单步0.17578度
	StepperMotor_Step(1, 30);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
//	Delay_ms(100);
	StepperMotor_Step(0, 20);
	StepperMotor_Step(1, 40);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
	
}

//右下
void step_motor_C_draw(){
	StepperMotor_SetDirection(0, CLOCKWISE);
	StepperMotor_SetDirection(1, COUNTER_CLOCKWISE);
	MotorBottom.count = 30;
	MotorTop.count = 30;
	//共30步
	StepperMotor_Step(0, 30);	//512对应顺时针转90度，单步0.17578度
	StepperMotor_Step(1, 60);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
//	Delay_ms(100);
	StepperMotor_Step(0, 40);
	StepperMotor_Step(1, 20);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
}

//左下
void step_motor_D_draw(){
	StepperMotor_SetDirection(0, CLOCKWISE);
	StepperMotor_SetDirection(1, CLOCKWISE);
	MotorBottom.count = 30;
	MotorTop.count = 30;
	//共30步
	StepperMotor_Step(0, 60);	//512对应顺时针转90度，单步0.17578度
	StepperMotor_Step(1, 30);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
//	Delay_ms(100);
	StepperMotor_Step(0, 20);
	StepperMotor_Step(1, 40);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
}

//左上
void step_motor_B_draw(){
	StepperMotor_SetDirection(0, COUNTER_CLOCKWISE);
	StepperMotor_SetDirection(1, CLOCKWISE);
	MotorBottom.count = 30;
	MotorTop.count = 30;
	//共30步
	StepperMotor_Step(0, 30);	//512对应顺时针转90度，单步0.17578度
	StepperMotor_Step(1, 60);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
//	Delay_ms(100);
	StepperMotor_Step(0, 40);
	StepperMotor_Step(1, 20);
	while(StepperMotor_IsRunning(0) == 0 && StepperMotor_IsRunning(1) == 0);
}