#include "servo.h"
extern TIM_HandleTypeDef htim3; 



void Servo_Unlock(void) {
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, SERVO_PWM_UNLOCKED);
}

/**
 * @brief 执行关锁动作 (回到 0 度)
 */
void Servo_Lock(void) {
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, SERVO_PWM_LOCKED);
}

void Servo_Init(void) {
    // 1. 启动定时器 PWM 通道
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    
    // 2. 初始状态设为锁门
    Servo_Lock();
}