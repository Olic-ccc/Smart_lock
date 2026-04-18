#include "app_global.h"
#include "AS608.h"
#include "oled.h"
#include "usart.h"
#include <stdio.h>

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
            xSemaphoreGive(Sem_Servo_Open); 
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