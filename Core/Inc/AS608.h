#include "main.h"
#include "usart.h"
#include "cmsis_os.h"
#include "circle_queue.h"
#include "gpio.h"
#ifndef __AS608_H__
#define __AS608_H__

void AS608_Init(void);


void AS608_Rx_Handler(void);

void AS608_SendCommand(uint8_t cmd,uint8_t* param,uint16_t paramLen);

void PS_GetImage();

void PS_Genchar(uint8_t BufferID);

void PS_RegModel(void);

void PS_Search(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum);

void PS_StoreChar(uint8_t BufferID,uint16_t PageID);

uint8_t AS608_WaitForReply(uint8_t *outBuf);

void PS_Match();
void WAK_Handler();
#endif