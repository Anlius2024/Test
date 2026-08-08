#include "stdlib.h"
#include "PID.h"



//extern float BaseSpeed;
//extern int32_t Encoder_FL, Encoder_FR, Encoder_BL, Encoder_BR;
//extern int8_t bottom_x, theta_x;
PIDController *stepbottom, *steptop;


float step_Kp 	= 		0.25;
float step_Ki 	=		0.00;
float step_Kd 	=		0.0;

//给PID赋初值
void PID_Init(void){
//    Speed0 = (PIDController*)malloc(sizeof(PIDController));
//    Speed1 = (PIDController*)malloc(sizeof(PIDController));
//    Speed2 = (PIDController*)malloc(sizeof(PIDController));
//    Speed3 = (PIDController*)malloc(sizeof(PIDController));
//    position = (PIDController*)malloc(sizeof(PIDController));
//    theta = (PIDController*)malloc(sizeof(PIDController));
    stepbottom = (PIDController*)malloc(sizeof(PIDController));
    steptop = (PIDController*)malloc(sizeof(PIDController));

//    Speed0->Kp = Speed_Kp;
//    Speed0->Ki = Speed_Ki;
//    Speed0->Kd = Speed_Kd;
//    Speed0->error_last = 0;
//    Speed0->error_now = 0;
//    Speed0->Integral = 0;
//    Speed1->Kp = Speed_Kp;
//    Speed1->Ki = Speed_Ki;
//    Speed1->Kd = Speed_Kd;
//    Speed1->error_last = 0;
//    Speed1->error_now = 0;
//    Speed1->Integral = 0;
//    Speed2->Kp = Speed_Kp;
//    Speed2->Ki = Speed_Ki;
//    Speed2->Kd = Speed_Kd;
//    Speed2->error_last = 0;
//    Speed2->error_now = 0;
//    Speed2->Integral = 0;
//    Speed3->Kp = Speed_Kp;
//    Speed3->Ki = Speed_Ki;
//    Speed3->Kd = Speed_Kd;
//    Speed3->error_last = 0;
//    Speed3->error_now = 0;
//    Speed3->Integral = 0;

//    position->Kp = position_Kp;
//    position->Ki = position_Ki;
//    position->Kd = position_Kd;
//    position->error_last = 0;
//    position->error_now = 0;
//    position->Integral = 0;

//    theta->Kp = theta_Kp;
//    theta->Ki = theta_Ki;
//    theta->Kd = theta_Kd;
//    theta->error_last = 0;
//    theta->error_now = 0;
//    theta->Integral = 0;

    stepbottom->Kp = step_Kp;
    stepbottom->Ki = step_Ki;
    stepbottom->Kd = step_Kd;
    stepbottom->error_last = 0;
    stepbottom->error_now = 0;
    stepbottom->Integral = 0;
    steptop->Kp = step_Kp;
    steptop->Ki = step_Ki;
    steptop->Kd = step_Kd;
    steptop->error_last = 0;
    steptop->error_now = 0;
    steptop->Integral = 0;


}

//根据传入的当前误差计算PID
void PID_Calculate(PIDController *pid, float error){
    float Differ, Proportion;
    pid->error_now = error;

    Proportion = (pid->error_now) * pid->Kp;
    pid->Integral += (pid->error_now) * pid->Ki;
    Differ = (pid->error_now - pid->error_last) * pid->Kd;

    pid->output = Proportion + pid->Integral + Differ;
    pid->error_last = pid->error_now;
//    OLED_ShowSignedNum(3, 10, (int8_t)pid->output*100, 3);
}

////根据编码器数值计算当前速度
//float PID_SpeedCal(int32_t encoder){
//    return encoder / 65.0 * 0.2056 / 0.1;
//}

////PID控制单个电机速度达到期望值
//void PID_MotorControl_One(int8_t MotorNum, float encoder, float target_speed){
//    float duty;
//    float error;
//    if(MotorNum>1)  target_speed = -target_speed;   //翻转因为安装导致的方向问题
//    PIDController *pid;
//    if(MotorNum == 0)       pid = Speed0;
//    else if(MotorNum == 1)  pid = Speed1;
//    else if(MotorNum == 2)  pid = Speed2;
//    else if(MotorNum == 3)  pid = Speed3;           
//    error = target_speed - PID_SpeedCal(encoder);   //PID计算
//    // OLED_MyShowSignedNum(3, 0, (int8_t)(error*100), 4);
//    PID_Calculate(pid, error);
//    duty = (Motor_GetDuty(MotorNum) + pid->output);
//    // duty = (int8_t)(pid->output);
//    if(duty>100)        duty = 100;
//    else if(duty<-100)  duty = -100;
//    // OLED_MyShowSignedNum(0, 0, (int8_t)pid->Integral, 4);
//    // OLED_MyShowSignedNum(3, 5, duty, 4);
//    Motor_MySpeedSetOne(MotorNum, duty);
//}

////OPENMV位置环
//void PID_OpenMv_Position(int8_t bottom_x){
//    PID_Calculate(position, bottom_x);
//}

////OPENMV角度环
//void PID_OpenMv_theta(int8_t theta_x){
//    PID_Calculate(theta, theta_x);
//}

////OPENMV总的PID输出，附加到原本的速度上实现转向，大于0右转（左轮加速右轮减速）
//void PID_OpenMv_AutoControl(void){
//    // float AddSpeed, FinalLeftSpeed, FinalRightSpeed;
//    // PID_OpenMv_Position(bottom_x);
//    // PID_OpenMv_theta(theta_x);
//    // AddSpeed = position->output + theta->output;
//    // FinalLeftSpeed = BaseSpeed + AddSpeed;
//    // FinalRightSpeed = BaseSpeed - AddSpeed;
//    // PID_MotorControl_One(0, Encoder_FL, FinalLeftSpeed);
//    // PID_MotorControl_One(2, Encoder_BL, FinalLeftSpeed);
//    // PID_MotorControl_One(1, Encoder_FR, FinalRightSpeed);
//    // PID_MotorControl_One(3, Encoder_BR, FinalRightSpeed);
//    PID_MotorControl_One(0, 20, BaseSpeed);
//    PID_MotorControl_One(2, 20, BaseSpeed);
//    PID_MotorControl_One(1, 20, BaseSpeed);
//    PID_MotorControl_One(3, 20, BaseSpeed);
//    // OLED_MyShowSignedNum(3, 0, (int8_t)(FinalLeftSpeed*100), 4);
//    // OLED_MyShowSignedNum(3, 5, (int8_t)(FinalRightSpeed*100), 4);
//}