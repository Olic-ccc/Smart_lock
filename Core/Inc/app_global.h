#ifndef __APP_GLOBAL_H
#define __APP_GLOBAL_H

#include "FreeRTOS.h"
#include "semphr.h"
#include "flash_user.h"
#include "cmsis_os.h"
extern BaseType_t FingerTask_ret;
extern BaseType_t KeyTask_ret;
extern BaseType_t RFIDTask_ret;
extern BaseType_t KeyBoardTask_ret;
extern TaskHandle_t KeyTaskHandle;
extern TaskHandle_t FingerTaskHandle;
extern TaskHandle_t RFIDTaskHandle;
extern TaskHandle_t KeyBoardTaskHandle;
extern TaskHandle_t ServoTaskHandle;
// 所有的信号量和互斥锁声明
extern SemaphoreHandle_t Sem_UART_Rx;
extern SemaphoreHandle_t Sem_Finger_Touch;
extern SemaphoreHandle_t Sem_Key_Press;
extern SemaphoreHandle_t Sem_RC522_IRQ;
extern SemaphoreHandle_t Interaction_Mutex;
extern SemaphoreHandle_t OLED_Mutex;
extern SemaphoreHandle_t Sem_Servo_Open;
extern volatile uint8_t KeyStatus; 


// 全局配置结构体
extern SysConfig_t g_sys_config;
extern uint32_t oled_busy_until;
extern uint8_t oled_needs_clear;
// 通用的消息显示函数声明
void OLED_Show_Message(char* msg, uint32_t duration_ms);
void Usart_SendString(char *str);
#endif