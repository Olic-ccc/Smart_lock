#include "task_key.h"
#include "app_global.h"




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
