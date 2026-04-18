#include "app_global.h"
#include "RC522_Driver.h"
#include "oled.h"
#include <stdio.h>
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
						xSemaphoreGive(Sem_Servo_Open); 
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
