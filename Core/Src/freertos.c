/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "AS608.h"
#include "usart.h"
#include "string.h"
#include <stdio.h>
#include "oled.h"
#include "RC522_Driver.h"
#include "KeyBoard.h"
#include "flash_user.h"
#include "servo.h"
#include "app_global.h"
#include "task_finger.h" // 每个任务的头文件
#include "task_rfid.h"
#include "task_keyboard.h"
#include "task_key.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */


/* USER CODE END Variables */
osThreadId defaultTaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

void ServoTask(void * argument) {
    for(;;) {
        // 等待开锁信号量
        if(xSemaphoreTake(Sem_Servo_Open, portMAX_DELAY) == pdTRUE) {
            Servo_Unlock();               // 调用驱动层开锁
            osDelay(3000);                // 保持 3 秒
            Servo_Lock();                 // 调用驱动层关锁
        }
    }
}
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
	AS608_Init();
	OLED_Init();
	RC522_Init();
	Servo_Init();
	Load_Config_From_Flash(&g_sys_config);
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
	OLED_Mutex = xSemaphoreCreateMutex();
	Sem_UART_Rx = xSemaphoreCreateBinary();
  Sem_Finger_Touch = xSemaphoreCreateBinary();
  Sem_Key_Press = xSemaphoreCreateBinary();
	Sem_RC522_IRQ = xSemaphoreCreateBinary();
	Interaction_Mutex = xSemaphoreCreateMutex();
	Sem_Servo_Open = xSemaphoreCreateBinary();	
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 512);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
	FingerTask_ret  =xTaskCreate(FingerTask,"FingerTask",512,NULL,2,&FingerTaskHandle);
	KeyTask_ret = xTaskCreate(KeyTask,"KeyTask",256,NULL,2,&KeyTaskHandle);
	RFIDTask_ret = xTaskCreate(RFIDTask,"RFIDTask",256,NULL,2,&RFIDTaskHandle);
	KeyBoardTask_ret = xTaskCreate(KeyBoardTask,"KeyBoardTask",256,NULL,2,&KeyBoardTaskHandle);
	xTaskCreate(ServoTask, "ServoTask", 128, NULL, 3, &ServoTaskHandle);
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	
  /* Infinite loop */
  for(;;)
  {
		TickType_t now = xTaskGetTickCount();
		if(oled_needs_clear&&(now>=oled_busy_until)){
			if(xSemaphoreTake(OLED_Mutex,0)==pdTRUE){
				OLED_Clear();
				oled_needs_clear = 0;
				xSemaphoreGive(OLED_Mutex);
			}
		}
		
    osDelay(10);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */











/* USER CODE END Application */
