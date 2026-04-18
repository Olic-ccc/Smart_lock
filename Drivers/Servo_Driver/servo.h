#ifndef __SERVO_H__
#define __SERVO_H__
#include "main.h"
#define SERVO_PWM_LOCKED   500   // 锁门位置 (0度)
#define SERVO_PWM_UNLOCKED 1500  // 开门位置 (90度)

// 函数声明
void Servo_Init(void);              // 舵机硬件初始化
void Servo_Unlock(void);            // 执行开锁动作
void Servo_Lock(void);              // 执行关锁动作
#endif