#ifndef __KEYBOARD_H__
#define __KEYBOARD_H__
#include "main.h"
#include "oled.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include "string.h"
#include "flash_user.h"

char KeyBoard_GetRaw(void);
void Handle_Key_Action(char key);
#endif