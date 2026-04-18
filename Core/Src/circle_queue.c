#include "circle_queue.h"

/*
函数：环形队列初始化
参数：无
返回值：无
*/
void CircleBuffer_Init(CircleBuffer_t*cb){
	cb->head = 0;
	cb->tail = 0;
}

/*
函数：环形队列写入数据
参数1：写入的数据
参数2：要写入的环形队列
*/
void CircleBuffer_Push(uint8_t data,CircleBuffer_t*cb){
	uint16_t next_head = (cb->head+1)%CIRCLE_BUF_SIZE;
	if(next_head != cb->tail){
		cb->buffer[cb->head] = data;
		cb->head = next_head;
	}
}
/*
函数：环形队列读取数据
参数：要读取的环形队列
返回值：读取的数据
*/
uint8_t CircleBuffer_Pop(CircleBuffer_t*cb){
	uint8_t data = 0;
	if(cb->head!=cb->tail){
		data = cb->buffer[cb->tail];
		cb->tail = (cb->tail+1)%CIRCLE_BUF_SIZE;
	}
	return data;
}

/*
函数：获取环形队列数据长度
参数：要获取长度的队列
返回值：队列的长度
*/
uint16_t CircleBuffer_GetCount(CircleBuffer_t*cb){
	if(cb->head >= cb->tail){
		return cb->head - cb->tail;
	}
	else{
		return CIRCLE_BUF_SIZE-(cb->tail - cb->head);
	}
}

/*
函数：获取指定位置的数据
参数1：要操作的环形队列
参数2：数据的位置
返回值：指定位置的数据
*/
uint8_t CircleBuffer_Peek(CircleBuffer_t *cb, uint16_t index){
	uint16_t real_index = (index+cb->tail) %CIRCLE_BUF_SIZE;
	return cb->buffer[real_index];
}

