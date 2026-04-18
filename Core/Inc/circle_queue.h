#include <stdio.h>
#include <stdint.h> 
#ifndef __CIRCLE_QUEUE_H__
#define __CIRCLE_QUEUE_H__
#define CIRCLE_BUF_SIZE 128
/*
定义环形队列结构体
包含：
	环形队列buffer
	头指针：指向下一个可写的位置
	尾指针：指向当前可读的位置
*/
typedef struct{
	uint8_t buffer[CIRCLE_BUF_SIZE];
	volatile uint16_t head;
	volatile uint16_t tail;
}CircleBuffer_t;

/*
函数：环形队列初始化
参数：无
返回值：无
*/
void CircleBuffer_Init(CircleBuffer_t*cb);

/*
函数：环形队列写入数据
参数1：写入的数据
参数2：要写入的环形队列
*/
void CircleBuffer_Push(uint8_t data,CircleBuffer_t*cb);

/*
函数：环形队列读取数据
参数：要读取的环形队列
返回值：读取的数据
*/
uint8_t CircleBuffer_Pop(CircleBuffer_t*cb);

/*
函数：获取环形队列数据长度
参数：要获取长度的队列
返回值：队列的长度
*/
uint16_t CircleBuffer_GetCount(CircleBuffer_t*cb);

/*
函数：获取指定位置的数据
参数1：要操作的环形队列
参数2：数据的位置
返回值：指定位置的数据
*/
uint8_t CircleBuffer_Peek(CircleBuffer_t *cb, uint16_t index);
#endif