#include "RC522_Driver.h"
#define MAX_LEN 16
extern SPI_HandleTypeDef hspi2;

volatile uint8_t g_rc522_irq_event = 0;

void WriteRawRC(uint8_t addr,uint8_t val){
	uint8_t header = (addr<<1)&0x7E;
	RC522_CS_LOW();
	HAL_SPI_Transmit(&hspi2,&header,1,10);
	HAL_SPI_Transmit(&hspi2,&val,1,10);
	RC522_CS_HIGH();
}


uint8_t ReadRawRC(uint8_t addr){
	uint8_t header = (addr<<1)|0x80;
	uint8_t res;
	RC522_CS_LOW();
	HAL_SPI_Transmit(&hspi2,&header,1,10);
	HAL_SPI_Receive(&hspi2,&res,1,10);
	RC522_CS_HIGH();
	return res;
}

/*
	函数功能：设置mask位为1的位为1
	参数：mask
*/
void SetBitMask(uint8_t reg, uint8_t mask){
	uint8_t tmp = ReadRawRC(reg);
  WriteRawRC(reg, tmp | mask);
}
/*
	函数功能：设置mask位为1的位为0
	参数：mask
*/
void ClearBitMask(uint8_t reg,uint8_t mask){
	uint8_t temp = ReadRawRC(reg);
	WriteRawRC(reg,temp&(~mask));
}
/*	
	函数功能：开启天线
*/
void RC522_AntennaOn(){
	uint8_t temp = ReadRawRC(TxControlReg);
	if(!(temp&0x03)){ //如果bit0和bit1不是1的话就强制置1 
		SetBitMask(TxControlReg,0x03);//bit0和bit1置1时开启天线
	}
}



void RC522_Init(void){
	RC522_RST_HIGH();
	HAL_Delay(10);
	RC522_RST_LOW();
	HAL_Delay(10);
	RC522_RST_HIGH();
	HAL_Delay(10);
	
	WriteRawRC(CommandReg, PCD_RESETPHASE); 
	WriteRawRC(TModeReg,0x8D);
	WriteRawRC(TReloadRegL, 30);     // 倒计时开始的数字
  WriteRawRC(TReloadRegH, 0);
	
	WriteRawRC(TxAutoReg,0x40);
	WriteRawRC(ModeReg,0x3D);
	
	WriteRawRC(DivIEnReg, 0x80);//设置IRQ为推挽输出
	WriteRawRC(ComIEnReg, 0xA2); //使能IRQ中断
  WriteRawRC(ComIrqReg, 0x7F);     // 写入0111 1111 表示将bit为1的位全部清0

  // 6. 打开天线：门卫开始向外发无线电波
  RC522_AntennaOn();
}

/**
 * 函数功能：RC522 和 ISO14443 卡片通信
 * 参数：
 *   command: RC522 指令 (寻卡用 PCD_TRANSCEIVE)
 *   sendData: 发送给卡片的数据
 *   sendLen: 发送数据的长度
 *   backData: 接收到的卡片返回数据
 *   backLen: 接收到的数据长度（位）
 * 返回值：MI_OK 成功, MI_ERR 失败
 */
int RC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint32_t *backLen) {
    int status = MI_ERR;
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;
    uint8_t lastBits;
    uint8_t n;
    uint32_t i;

    // 1. 根据命令设置中断标志
    if (command == PCD_AUTHENT) {
        irqEn = 0x12;   // 允许 Idle 和 Err 中断
        waitIRq = 0x10; // 等待 Idle 中断
    }
    if (command == PCD_TRANSCEIVE) {
        irqEn = 0x77;   // 允许 Tx, Rx, Idle, HiAlert, LoAlert, Err 中断 (参考手册 p.68)
        waitIRq = 0x30; // 等待 Rx 和 Idle 中断
    }

    // 2. 准备阶段
    WriteRawRC(ComIEnReg, irqEn | 0x80); // 设置中断允许
    ClearBitMask(ComIrqReg, 0x80);        // 清除中断标志位
    SetBitMask(FIFOLevelReg, 0x80);       // Flush FIFO: 清除 FIFO (参考手册 p.21)
    WriteRawRC(CommandReg, PCD_IDLE);    // 取消当前指令

    // 3. 将数据写入 FIFO
    for (i = 0; i < sendLen; i++) {
        WriteRawRC(FIFODataReg, sendData[i]);
    }

    // 4. 执行命令
    WriteRawRC(CommandReg, command);
    if (command == PCD_TRANSCEIVE) {
        SetBitMask(BitFramingReg, 0x80); // StartSend=1, 开始发送 (参考手册 p.23)
    }

    // 5. 等待通信完成
    i = 2000; // 根据时钟频率调整超时等待
    do {
        n = ReadRawRC(ComIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitIRq)); // 等待超时或者中断或错误

    ClearBitMask(BitFramingReg, 0x80); // 停止发送

    // 6. 检查结果
    if (i != 0) {
        if (!(ReadRawRC(ErrorReg) & 0x1B)) { // 检查是否有 BufferOvfl, CollErr, ParityErr, ProtocolErr
            status = MI_OK;
            if (n & irqEn & 0x01) {
                status = MI_NOTAGERR;//只有允许了定时器中断”并且“它确实发生了”**，条件才成立。
            }

            if (command == PCD_TRANSCEIVE) {
                n = ReadRawRC(FIFOLevelReg);
                lastBits = ReadRawRC(ControlReg) & 0x07; // 最后接收到的有效位数
                if (lastBits) {
                    *backLen = (n - 1) * 8 + lastBits;
                } else {
                    *backLen = n * 8;
                }

                if (n == 0) n = 1;
                if (n > 16) n = 16; // 限制长度

                for (i = 0; i < n; i++) {
                    backData[i] = ReadRawRC(FIFODataReg); // 从 FIFO 读回数据
                }
            }
        } else {
            status = MI_ERR;
        }
    }
    return status;
}

/**
 * 寻卡
 * reqMode: 寻卡方式 (PICC_REQIDL: 寻天线内未置暂停状态的卡)
 * TagType: 返回卡片类型 (2字节)
 */
int RC522_Request(uint8_t reqMode, uint8_t *TagType) {
    int status;
    uint32_t backBits;
    uint8_t buffer[MAX_LEN];

    WriteRawRC(BitFramingReg, 0x07); // 发送 7 位数据 (REQIDL 是 7 位的短帧)

    buffer[0] = reqMode;
    status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 1, buffer, &backBits);

    if ((status == MI_OK) && (backBits == 0x10)) { // 正常应答为 16 位
        TagType[0] = buffer[0];
        TagType[1] = buffer[1];
    } else {
        status = MI_ERR;
    }
    return status;
}


/**
 * 防冲突，获取卡片序列号
 * serNum: 保存 5 字节 UID (4字节序列号 + 1字节校验和)
 */
int RC522_Anticoll(uint8_t *serNum) {
    int status;
    uint8_t i;
    uint8_t serNumCheck = 0;
    uint32_t unLen;
    uint8_t buffer[MAX_LEN];

    WriteRawRC(BitFramingReg, 0x00); // 清除最后一位有效位的设置

    buffer[0] = PICC_ANTICOLL1; // 0x93
    buffer[1] = 0x20;           // 0x20 表示 2 个字节的命令

    status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 2, buffer, &unLen);

    if (status == MI_OK) {
        // 校验 UID (参考手册第 9 页：Manchester 编码与位碰撞)
        for (i = 0; i < 4; i++) {
            serNum[i] = buffer[i];
            serNumCheck ^= buffer[i];
        }
        if (serNumCheck != buffer[i]) {
            status = MI_ERR; // 校验失败
        }
    }
    return status;
}


/**
 * 使用 RC522 硬件计算 CRC
 */
void CalulateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData) {
    uint8_t i, n;

    ClearBitMask(DivIRqReg, 0x04);      // 清除 CRCIRq 中断标志 (p.17)
    SetBitMask(FIFOLevelReg, 0x80);     // 清空 FIFO (p.21)
    
    for (i = 0; i < len; i++) {
        WriteRawRC(FIFODataReg, pIndata[i]); // 写入待计算数据
    }
    
    WriteRawRC(CommandReg, PCD_CALCCRC); // 启动计算命令 (p.72)

    // 等待计算完成
    i = 0xFF;
    do {
        n = ReadRawRC(DivIRqReg);
        i--;
    } while ((i != 0) && !(n & 0x04));   // 等待 CRCIRq 位变1

    // 读取计算结果
    pOutData[0] = ReadRawRC(CRCResultReg_Lo);
    pOutData[1] = ReadRawRC(CRCResultReg_Hi);
}
//选卡函数
int RC522_Select(uint8_t *serNum){
	int status;
	uint32_t unLen;
	uint8_t buffer[MAX_LEN];
	uint8_t bcc = 0;
	buffer[0] = PICC_SELECT;
	buffer[1] = PICC_SELECT_NVB;
	for(uint8_t i =0;i<4;i++){
		buffer[i+2] = *(serNum+i);
		bcc^=serNum[i];
	}
	buffer[6] = bcc;
	CalulateCRC(buffer, 7, &buffer[7]);
	status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 9, buffer, &unLen);//将选卡指令包发送给卡片
	if ((status == MI_OK) && (unLen == 0x18)) return MI_OK;//卡片的应答SAK长度为3个字节即24位
  else return MI_ERR;
}	

//休眠函数
void RC522_Halt(void) {
    uint32_t unLen;
    uint8_t buffer[MAX_LEN];

    // 1. 设置休眠命令
    buffer[0] = PICC_HALT;  // 通常是 0x50
    // 2. 协议规定第二字节必须是 0
    buffer[1] = 0;          
    
    // 3. 计算 CRC 校验
    // 注意：这里传的是 &buffer[2]，因为前面只有 2 个字节的数据
    // 结果会填在 buffer[2] 和 buffer[3]
    CalulateCRC(buffer, 2, &buffer[2]); 

    // 4. 发送指令
    // 发送长度为 4 字节（2字节命令 + 2字节CRC）
    RC522_ToCard(PCD_TRANSCEIVE, buffer, 4, buffer, &unLen);
}
