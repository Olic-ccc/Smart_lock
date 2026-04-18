#include "key.h"
#include "stdio.h"
uint8_t KeyStatus = 0;

uint8_t KeyHandler(){
    if(KeyStatus == 1){
        KeyStatus = 0;
        return 1;
    }
    else return 0;
}