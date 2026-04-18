#include "app_global.h"
#include "KeyBoard.h"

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