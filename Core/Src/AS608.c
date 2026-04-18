#include "AS608.h"
#include "string.h"
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart1;
extern SemaphoreHandle_t Sem_UART_Rx;
extern SemaphoreHandle_t Sem_Finger_Touch;
CircleBuffer_t AS608_RxBuf;
uint8_t AS608_RxByte;

/*
函数：AS608初始化
参数：无
返回值：无
*/
void AS608_Init(void){
		HAL_UART_Receive_IT(&huart4,&AS608_RxByte,1);
		CircleBuffer_Init(&AS608_RxBuf);
}

/*
函数：AS608接收服务函数，用于解析AS608发送的应答数据包
作用：解析数据包，并释放信号量，通知数据接收完毕
参数：无
返回值：无
*/
void AS608_Rx_Handler(void){
	static uint16_t TotalLength = 0xFFFF;
	CircleBuffer_Push(AS608_RxByte,&AS608_RxBuf);
	if(TotalLength == 0xFFFF && CircleBuffer_GetCount(&AS608_RxBuf) >= 9){//当环形队列长度为9时，当前写入的数据是包长度
		uint8_t HData,LData; 
		uint16_t PacketLength;
		HData = CircleBuffer_Peek(&AS608_RxBuf,7);
		LData = CircleBuffer_Peek(&AS608_RxBuf,8);
		PacketLength = (uint16_t)(HData<<8)|LData;
		TotalLength = 9+PacketLength;
	}
	if(CircleBuffer_GetCount(&AS608_RxBuf) ==TotalLength ){
		 // --- 核心修改开始 ---
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        
        // 使用 ISR 专用版本
        xSemaphoreGiveFromISR(Sem_UART_Rx, &xHigherPriorityTaskWoken);
        
        // 如果唤醒了高优先级任务（比如正在等这个信号量的指纹任务），立即切换
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		TotalLength = 0xFFFF;
	}
}

/*
函数：AS608发送命令
参数1：发送的指令
参数2：指令需要用到的参数
参数3：使用的参数的长度
返回值：无
函数功能：通过此函数可以发送指定的命令格式
*/
void AS608_SendCommand(uint8_t cmd,uint8_t* param,uint16_t paramLen){
	uint8_t sendBuf[32];
	uint8_t idx = 0;
	uint16_t PacketLen;
	uint16_t checkSum;
	uint16_t i;
	//包头
	sendBuf[idx++] = 0xEF; //idx = 1
	sendBuf[idx++] = 0x01; //idx = 2
	//芯片地址
	sendBuf[idx++] = 0xFF;
	sendBuf[idx++] = 0xFF;
	sendBuf[idx++] = 0xFF;
	sendBuf[idx++] = 0xFF;
	//包标识
	sendBuf[idx++] = 0x01;
	//包长度
	PacketLen = 1+paramLen+2;
	sendBuf[idx++] = (PacketLen>>8)&0xFF;
	sendBuf[idx++] = PacketLen&0xFF;
	//指令
	sendBuf[idx++] = cmd;
	//参数
	if(paramLen > 0 && param!=NULL){
		memcpy(&sendBuf[idx],param,paramLen);
		idx +=paramLen;
	}
	//校验和
	checkSum = 0x01 + PacketLen + cmd; 
  for (i = 0; i < paramLen; i++) {
        checkSum += param[i];
  }
	sendBuf[idx++] = (checkSum >> 8) & 0xFF;
  sendBuf[idx++] = checkSum & 0xFF;
	
	HAL_UART_Transmit(&huart4,sendBuf,idx,100);

}

/*
函数：PS_GetImage
参数：无
返回值：无
函数功能：发送录入图像的指令
*/
void PS_GetImage(void){
	AS608_SendCommand(0x01,NULL,0);
}

/*
函数：PS_Genchar
参数：BufferID(特征缓冲区号)
返回值：无
函数功能：将 ImageBuffer 中的原始图像生成指纹特征文件存于 CharBuffer1 或 CharBuffer2
           具体存在哪由BufferID决定
*/
void PS_Genchar(uint8_t BufferID){
  AS608_SendCommand(0x02,&BufferID,1);
}

/*
函数：PS_RegModel
参数：无
返回值：无
函数功能：将 CharBuffer1 与 CharBuffer2 中的特征文件合并生成 模板，结果存于 CharBuffer1 与 CharBuffer2。
*/
void PS_RegModel(void){
 AS608_SendCommand(0x05,NULL,0);
}
/*
函数：PS_StaIO
参数：无
返回值：1代表高电平 0代表低电平
函数功能：读取wak引脚的电平，高电平有效
*/
uint8_t PS_StaIO(void){
	if(HAL_GPIO_ReadPin(AS608_WAK_GPIO_Port,AS608_WAK_Pin)==SET){
		return 1;
	}
	else return 0;
}

/*
函数：PS_Search
参数1：BufferID 特征缓冲区
参数2：StartPage 起始页 表示从哪开始找
参数3：PageNum 一共要找多少页
返回值：无
函数功能：以BufferID中的特征文件搜索指定的指纹库
*/
void PS_Search(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum){
	uint8_t params[5];
	params[0] = BufferID;
	params[1] = (StartPage>>8)&0xFF;
	params[2] = StartPage&0xFF;
	params[3] = (PageNum>>8)&0xFF;
	params[4] = PageNum&0xFF;
	 AS608_SendCommand(0x04,params,5);
}

void PS_StoreChar(uint8_t BufferID,uint16_t PageID){
	uint8_t params[3];
	params[0] = BufferID;
	params[1] = (PageID>>8)&0xFF;
	params[2] = PageID&0xFF;
	AS608_SendCommand(0x06, params, 3);
}

void PS_Match(){
	 AS608_SendCommand(0x03, NULL, 0);
}

// --- 串口中断回调 (AS608) ---
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance== UART4) {
	   //HAL_UART_Transmit(&huart1, &AS608_RxByte, 1, 10); //测试AS608的应答功能
       AS608_Rx_Handler();
	   //HAL_UART_Transmit(&huart1, &AS608_RxByte, 1, 10); //测试AS608的应答功能
	   HAL_UART_Receive_IT(&huart4,&AS608_RxByte,1);
    }
}

void WAK_Handler(){
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	xSemaphoreGiveFromISR(Sem_Finger_Touch,&xHigherPriorityTaskWoken);
	portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}


uint8_t AS608_WaitForReply(uint8_t *outBuf){
	if(xSemaphoreTake(Sem_UART_Rx,1000)!=pdTRUE)
	{
		return 1;
	}
	uint8_t H = CircleBuffer_Peek(&AS608_RxBuf,7);
	uint8_t L = CircleBuffer_Peek(&AS608_RxBuf,8);
	uint16_t PacketLen  =  (uint16_t)(H << 8) | L;
	uint16_t TotalLen = 9 + PacketLen;

    // 3. 【搬运数据】
    // 把数据从环形队列(AS608_RxBuf) 搬运到 你的临时数组(outBuf)
    // 同时 Pop 操作会清空环形队列，为下一次接收腾出空间
    for (int i = 0; i < TotalLen; i++) {
        outBuf[i] = CircleBuffer_Pop(&AS608_RxBuf);
    }

    return 0; // 返回 0 表示成功
}

