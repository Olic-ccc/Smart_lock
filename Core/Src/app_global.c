#include "app_global.h"
#include "oled.h"

extern UART_HandleTypeDef huart1;
uint32_t oled_busy_until = 0;
uint8_t oled_needs_clear = 0;
SemaphoreHandle_t Sem_UART_Rx;//串口信号量
SemaphoreHandle_t Sem_Finger_Touch;//wak信号量
SemaphoreHandle_t Sem_Key_Press;//按键信号量
SemaphoreHandle_t Sem_RC522_IRQ;//IRQ信号量
SemaphoreHandle_t Interaction_Mutex; // 交互互斥锁
SemaphoreHandle_t OLED_Mutex;
SemaphoreHandle_t Sem_Servo_Open;      // 舵机开锁信号量
BaseType_t FingerTask_ret;
BaseType_t KeyTask_ret;
BaseType_t RFIDTask_ret;
BaseType_t KeyBoardTask_ret;
TaskHandle_t KeyTaskHandle;
TaskHandle_t FingerTaskHandle;
TaskHandle_t RFIDTaskHandle;
TaskHandle_t KeyBoardTaskHandle;
TaskHandle_t ServoTaskHandle;

volatile uint8_t KeyStatus = 0;
SysConfig_t g_sys_config = { .password = "123456", .rfid_enrolled = 0 };


void Usart_SendString(char *str) {
    HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), 100);
}

void OLED_Show_Message(char*msg,uint32_t duration_ms){
	if(xSemaphoreTake(OLED_Mutex, portMAX_DELAY) == pdTRUE){
		OLED_Clear();
		OLED_ShowString(0,1,msg);
		oled_busy_until = xTaskGetTickCount()+pdMS_TO_TICKS(duration_ms);
		oled_needs_clear = 1;
		xSemaphoreGive(OLED_Mutex);
	}
}