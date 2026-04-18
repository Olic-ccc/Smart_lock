#ifndef __KEY_H__
#define __KEY_H__
#include "gpio.h"
#include "cmsis_os.h"
#include <stdio.h>

extern uint8_t KeyStatus;
uint8_t KeyHandler();
#endif