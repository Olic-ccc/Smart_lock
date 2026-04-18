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
uint32_t oled_busy_until = 0;
uint8_t oled_needs_clear = 0;
volatile uint8_t KeyStatus = 0;
SemaphoreHandle_t Sem_UART_Rx;//串口信号量
SemaphoreHandle_t Sem_Finger_Touch;//wak信号量
SemaphoreHandle_t Sem_Key_Press;//按键信号量
SemaphoreHandle_t Sem_RC522_IRQ;//IRQ信号量
SemaphoreHandle_t Interaction_Mutex; // 交互互斥锁
SemaphoreHandle_t OLED_Mutex;
BaseType_t FingerTask_ret;
BaseType_t KeyTask_ret;
BaseType_t RFIDTask_ret;
BaseType_t KeyBoardTask_ret;
TaskHandle_t KeyTaskHandle;
TaskHandle_t FingerTaskHandle;
TaskHandle_t RFIDTaskHandle;
TaskHandle_t KeyBoardTaskHandle;
SysConfig_t g_sys_config = { .password = "123456", .rfid_enrolled = 0 };


/* USER CODE END Variables */
osThreadId defaultTaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void FingerTask();
void KeyTask();
void RFIDTask();
void KeyBoardTask();
void OLED_Show_Message(char*msg,uint32_t duration_ms){
	if(xSemaphoreTake(OLED_Mutex, portMAX_DELAY) == pdTRUE){
		OLED_Clear();
		OLED_ShowString(0,1,msg);
		oled_busy_until = xTaskGetTickCount()+pdMS_TO_TICKS(duration_ms);
		oled_needs_clear = 1;
		xSemaphoreGive(OLED_Mutex);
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

void Usart_SendString(char *str) {
    HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), 100);
}

void Run_Search_Flow() {
    uint8_t rxBuf[32];
    uint16_t m_pageID;   
    uint16_t m_score;    
    char str[64];
		OLED_Show_Message("Start Searching",1000);
    Usart_SendString("--- Start Searching ---\r\n");

    
    PS_GetImage();
    if (AS608_WaitForReply(rxBuf) != 0 || rxBuf[9] != 0x00) {
        Usart_SendString("No Finger Detected or Image Error\r\n");
				OLED_Show_Message("No Finger",1000);
        return;
    }

    
    PS_Genchar(1); 
    if (AS608_WaitForReply(rxBuf) != 0 || rxBuf[9] != 0x00) {
        Usart_SendString("Failed to generate Character\r\n");
				
        return;
    }

    
    PS_Search(1, 0, 300); 
    if (AS608_WaitForReply(rxBuf) == 0) {
        if (rxBuf[9] == 0x00) {
            
            m_pageID = (rxBuf[10] << 8) | rxBuf[11];
            m_score  = (rxBuf[12] << 8) | rxBuf[13];

            sprintf(str, "Match Found! ID: %d, Score: %d\r\n", m_pageID, m_score);
            Usart_SendString(str);
						OLED_Show_Message("Welcome",1000);
           
            // HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, SET);
        } 
        else if (rxBuf[9] == 0x09) {
            Usart_SendString("Fingerprint NOT Found in Library\r\n");
						
						OLED_Show_Message("Not Found",1000);
        } 
        else {
            sprintf(str, "Search Error! Code: 0x%02X\r\n", rxBuf[9]);
            Usart_SendString(str);
        }
    } else {
        Usart_SendString("Module Timeout\r\n");
				OLED_Show_Message("Timeout",1000);
    }
}


static uint16_t next_id = 0; 



void Run_Enroll_Flow() {
  uint8_t rxBuf[32];
	uint8_t processnum = 0;
	uint8_t  i = 0;
	while(1){
		if(KeyStatus == 0) {
      Usart_SendString("Mode Switched! Canceling Enroll...\r\n");
			OLED_Show_Message("Mode Switched",1000);
        return; 
    }
		switch(processnum){
			case 0:
				i++;
				Usart_SendString("Press Finger\r\n");
				PS_GetImage();
				if(AS608_WaitForReply(rxBuf)==0 && rxBuf[9]==0x00){
					PS_Genchar(1);
					if(AS608_WaitForReply(rxBuf)==0 && rxBuf[9]==0x00){
						Usart_SendString("Finger OK\r\n");
						Usart_SendString("Please Lift Finger\r\n");
						OLED_Show_Message("Finger OK",1000);
						OLED_Show_Message("Lift Finger",1000);
            while(HAL_GPIO_ReadPin(AS608_WAK_GPIO_Port, AS608_WAK_Pin) == GPIO_PIN_SET) {
               osDelay(50); 
            }
						i = 0;
						processnum = 1;
					}
					else{
						Usart_SendString("GenChar Error\r\n");
						OLED_Clear();
						OLED_ShowString(0,0,"GencharErr");
						HAL_UART_Transmit(&huart1, &rxBuf[9], 1, 100); 
					} 
				} 
				else {
					Usart_SendString("GetImage Error\r\n");
					OLED_Clear();
					OLED_ShowString(0,0,"GetImgErr");
					HAL_UART_Transmit(&huart1, &rxBuf[9], 1, 100); 
				}
				break;
			case 1:
				i++;
				Usart_SendString("Press again\r\n");
				OLED_Clear();
				OLED_Show_Message("Press ",1000);
				PS_GetImage();
				if(AS608_WaitForReply(rxBuf)==0 && rxBuf[9]==0x00){
					PS_Genchar(2);
					if(AS608_WaitForReply(rxBuf)==0 && rxBuf[9]==0x00){
						Usart_SendString("Finger OK\r\n");
					  OLED_Show_Message("OK",1000);
						i = 0;
						processnum = 2;
					}
					else Usart_SendString("Genchar2 Error\r\n");
				}
				else {
					Usart_SendString("GetImage2 Error\r\n");
					HAL_UART_Transmit(&huart1, &rxBuf[9], 1, 100);
				}
				break;
			case 2:
				Usart_SendString("Matching...\r\n");
				OLED_Show_Message("Matching",1000);
			  PS_Match();
				if(AS608_WaitForReply(rxBuf)==0&&rxBuf[9]==0x00){
					Usart_SendString("Match Success\r\n");
					OLED_Show_Message("Match success",1000);
					processnum = 3;
				}
				else{
					OLED_Clear();
					OLED_Show_Message("Match fail",1000);
					Usart_SendString("Match Fail\r\n");
					i = 0;
					processnum = 0;
				}
				osDelay(500);
				break;
			case 3:
				PS_RegModel();
				if(AS608_WaitForReply(rxBuf)==0&&rxBuf[9]==0x00){
					Usart_SendString("Reg Sucess\r\n");
					OLED_Show_Message("Reg success",1000);
					processnum = 4;
				}
				else{
					processnum = 0;
					Usart_SendString("Reg Fail\r\n");
					OLED_Show_Message("Reg Fail",1000);
				}
				osDelay(1000);
				break;
			case 4:
				PS_StoreChar(2,next_id);
				if(AS608_WaitForReply(rxBuf)==0&&rxBuf[9]==0x00){
					Usart_SendString("Store Success\r\n");
					OLED_Show_Message("Stored",1000);
					next_id++;
					return;
				}
				else{
					Usart_SendString("Store Fail\r\n");
					OLED_Show_Message("Store fail",1000);
					processnum = 0;
				}
				break;
		}
		osDelay(400);
		if(i ==10){
			OLED_Show_Message("EXIT",1000);
			break;
		}
	}
	return;
}
void FingerTask(){
  for(;;){
    if(xSemaphoreTake(Sem_Finger_Touch,portMAX_DELAY)==pdTRUE)
    {
      osDelay(50);
			 if(xSemaphoreTake(Interaction_Mutex, pdMS_TO_TICKS(100)) == pdTRUE){
				 if(HAL_GPIO_ReadPin(AS608_WAK_GPIO_Port,AS608_WAK_Pin)==SET){
					if(KeyStatus == 0)
					{
						uint8_t data = 'a';
						HAL_UART_Transmit(&huart1,&data,1,10);
						OLED_Show_Message("Search Mode",1000);
						Run_Search_Flow();
					}
					else if(KeyStatus == 1)
					{
						uint8_t data = 'b';
						HAL_UART_Transmit(&huart1,&data,1,10);
						OLED_Show_Message("Enroll Mode",1000);
						Run_Enroll_Flow();
					}
					while(HAL_GPIO_ReadPin(AS608_WAK_GPIO_Port,AS608_WAK_Pin)==SET)
					{
						osDelay(100);
					}
				}
				xSemaphoreGive(Interaction_Mutex);
			 }
    }
  }
}

void KeyTask(){
  for(;;){
    if(xSemaphoreTake(Sem_Key_Press,portMAX_DELAY)){
        osDelay(20);
        if(HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin)==RESET){
          KeyStatus = !KeyStatus;
          while(HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin)==RESET){
            osDelay(10);
          }
        }
    }
  }
}

void RFIDTask(){
	uint8_t status;
  uint8_t TagType[2];
  uint8_t UID[5];
	
	while(1){
		if(xSemaphoreTake(Interaction_Mutex, 0) == pdTRUE) {
			 status = RC522_Request(PICC_REQIDL, TagType);
			if (status == MI_OK) {
        printf("\r\nCard Found! Type: 0x%02X%02X\r\n", TagType[0], TagType[1]);
        status = RC522_Anticoll(UID);
        if (status == MI_OK) {
					if(RC522_Select(UID)== MI_OK){
						OLED_Show_Message("RFID Card OK", 1000);
            printf("Card UID: %02X %02X %02X %02X\r\n", UID[0], UID[1], UID[2], UID[3]);
					}
           else Usart_SendString("Select Fail");
        } else {
            Usart_SendString("Anticollision Error!\r\n");
        }
				RC522_Halt();
			}
			xSemaphoreGive(Interaction_Mutex);
		}
		osDelay(200); 
	}
}

void KeyBoardTask(){
	typedef enum{
		KS_IDLE= 0,
		KS_CONFIRM,
		KS_RELEASE
	}KeyState_t;
	KeyState_t state = KS_IDLE;
	char last_raw_key = 0;
	for(;;){
		char current_raw_key = KeyBoard_GetRaw();
		switch(state){
			case KS_IDLE:
				if(current_raw_key!=0){
					last_raw_key = current_raw_key;
					state = KS_CONFIRM;
				}
				break;
			case KS_CONFIRM:
				if(current_raw_key == last_raw_key&&current_raw_key!=0){
					if(xSemaphoreTake(Interaction_Mutex, 0) == pdTRUE) {
						Handle_Key_Action(current_raw_key);
					  printf("Key:%c \r\n",current_raw_key);
						xSemaphoreGive(Interaction_Mutex);
					}
					state = KS_RELEASE;
				}
				else{
					state = KS_IDLE;
				}
				break;
			case KS_RELEASE:
				if(current_raw_key == 0){
					state = KS_IDLE;
				}
				break;
		}
		osDelay(20);
	}	
}
/* USER CODE END Application */
