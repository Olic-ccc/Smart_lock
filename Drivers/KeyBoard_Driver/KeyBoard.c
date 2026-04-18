#include "KeyBoard.h"
extern SemaphoreHandle_t OLED_Mutex;
extern void OLED_Show_Message(char*msg,uint32_t duration_ms);
extern SemaphoreHandle_t Sem_Servo_Open;
char KeyMap[4][4]={
{'1','2','3','A'},
{'4','5','6','B'},
{'7','8','9','C'},
{'*','0','#','D'}
};


static char InputBuffer[10];
static uint8_t InputLen = 0;

typedef enum{
	LOCK_MODE_UNLOCK,
	LOCK_MODE_VERIFY,
	LOCK_MODE_ENROLL
}LockSystemMode_t;

LockSystemMode_t SystemMode = LOCK_MODE_UNLOCK;

char KeyBoard_GetRaw(void){
	GPIO_TypeDef*R_Ports[]={KEY_PIN6_GPIO_Port,KEY_PIN7_GPIO_Port,KEY_PIN8_GPIO_Port,KEY_PIN9_GPIO_Port};
	uint16_t R_Pins[] = {KEY_PIN6_Pin,KEY_PIN7_Pin,KEY_PIN8_Pin,KEY_PIN9_Pin};
	
	GPIO_TypeDef*C_Ports[]={KEY_PIN2_GPIO_Port,KEY_PIN3_GPIO_Port,KEY_PIN4_GPIO_Port,KEY_PIN5_GPIO_Port};
	uint16_t C_Pins[]={KEY_PIN2_Pin,KEY_PIN3_Pin,KEY_PIN4_Pin,KEY_PIN5_Pin};
	for(int i =0;i<4;i++){
		HAL_GPIO_WritePin(KEY_PIN6_GPIO_Port,KEY_PIN6_Pin,GPIO_PIN_SET);
		HAL_GPIO_WritePin(KEY_PIN7_GPIO_Port,KEY_PIN7_Pin,GPIO_PIN_SET);
		HAL_GPIO_WritePin(KEY_PIN8_GPIO_Port,KEY_PIN8_Pin,GPIO_PIN_SET);
		HAL_GPIO_WritePin(KEY_PIN9_GPIO_Port,KEY_PIN9_Pin,GPIO_PIN_SET);
		
		HAL_GPIO_WritePin(R_Ports[i],R_Pins[i],GPIO_PIN_RESET);
		for(int j = 0; j < 4; j++){
			if(HAL_GPIO_ReadPin(C_Ports[j], C_Pins[j]) == GPIO_PIN_RESET){
				 return KeyMap[i][j];
			}
		}
	}
	return 0;
}

void Handle_Key_Action(char key){
	if((key>='0'&& key<='9')||key=='#'||key=='*'){
		if(InputLen<6){
			InputBuffer[InputLen++] = key;
			InputBuffer[InputLen] = '\0';
			if(xSemaphoreTake(OLED_Mutex,portMAX_DELAY)==pdTRUE){
				OLED_ShowChar((InputLen-1)*8,1,key);
				osDelay(300);
				OLED_ShowChar((InputLen-1)*8,1,'*');
				xSemaphoreGive(OLED_Mutex); 
			}
		}
		return;
	}
	switch(key){
		case 'A':
			if(SystemMode == LOCK_MODE_UNLOCK){
				SystemMode = LOCK_MODE_VERIFY;
				memset(InputBuffer, 0, 7);
				OLED_Show_Message("Verify OLDPASS:",1000);
			}
			break;
		case 'B':
			SystemMode = LOCK_MODE_UNLOCK;
			memset(InputBuffer, 0, 7);
			InputLen = 0;
			OLED_Show_Message("Backed",500); 
			return;
			break;
		case 'C':
			if(SystemMode == LOCK_MODE_UNLOCK){
				if(strcmp(InputBuffer,g_sys_config.password)==0){
					OLED_Show_Message("Welcome!",1000);
					xSemaphoreGive(Sem_Servo_Open);
					memset(InputBuffer, 0, 7);
					InputLen = 0;
				}
			  else{
					OLED_Show_Message("PASSWORD WRONG!",1000);
					memset(InputBuffer, 0, 7);
					InputLen = 0;
				}
			}
			else if(SystemMode == LOCK_MODE_VERIFY){
				if(strcmp(InputBuffer,g_sys_config.password)==0){
					OLED_Show_Message("VERIFY PASS",1000);
					SystemMode = LOCK_MODE_ENROLL;
					OLED_Show_Message("New Password:",1000);
					memset(InputBuffer, 0, 7);
					InputLen = 0;
				}
				else{
					OLED_Show_Message("VERIFY FAIL",1000);
					SystemMode = LOCK_MODE_UNLOCK;
					memset(InputBuffer, 0, 7);
					InputLen = 0;
				}
			}
		 else if(SystemMode==LOCK_MODE_ENROLL){
			strcpy(g_sys_config.password, InputBuffer); 
			Save_Config_To_Flash(&g_sys_config);
			SystemMode = LOCK_MODE_UNLOCK;
			OLED_Show_Message("New PWD STORED",1000);
			memset(InputBuffer, 0, 7);
			InputLen = 0;
		 }
		 break;
		case 'D':
			if(InputLen>0){
				InputLen--;
				InputBuffer[InputLen]='\0';
				if(xSemaphoreTake(OLED_Mutex,portMAX_DELAY)==pdTRUE){
					OLED_ShowChar(InputLen * 8, 1, ' '); 
					xSemaphoreGive(OLED_Mutex); 
				}
			}
			break;
	}
}

