#ifndef __RC522_H
#define __RC522_H


#include "main.h"    // 包含 HAL 库和引脚定义
#include <stdint.h>  // 包含 uint8_t 等类型定义


#define RC522_CS_PORT         GPIOE
#define RC522_CS_PIN          GPIO_PIN_14

#define RC522_RST_PORT        GPIOE
#define RC522_RST_PIN         GPIO_PIN_15

#define RC522_IRQ_PORT        GPIOB
#define RC522_IRQ_PIN         GPIO_PIN_11

#define RC522_CS_LOW()        HAL_GPIO_WritePin(RC522_CS_PORT, RC522_CS_PIN, GPIO_PIN_RESET)
#define RC522_CS_HIGH()       HAL_GPIO_WritePin(RC522_CS_PORT, RC522_CS_PIN, GPIO_PIN_SET)

#define RC522_RST_LOW()       HAL_GPIO_WritePin(RC522_RST_PORT, RC522_RST_PIN, GPIO_PIN_RESET)
#define RC522_RST_HIGH()      HAL_GPIO_WritePin(RC522_RST_PORT, RC522_RST_PIN, GPIO_PIN_SET)

/* 4. RC522 寄存器地址定义 (对应手册第11-12页) 
      规范做法：按 Page 分组，保持手册原始名称 */
// Page 0: 命令与状态
#define CommandReg            0x01
#define ComIEnReg             0x02
#define DivIEnReg							0x03
#define ComIrqReg             0x04
#define DivIRqReg							0x05
#define ErrorReg              0x06
#define Status1Reg            0x07
#define Status2Reg            0x08
#define FIFODataReg           0x09
#define FIFOLevelReg          0x0A
#define WaterLevelReg         0x0B
#define ControlReg            0x0C
#define BitFramingReg         0x0D
#define CollReg               0x0E

// Page 1: 通信配置
#define ModeReg               0x11
#define TxModeReg             0x12
#define RxModeReg             0x13
#define TxControlReg          0x14
#define TxAutoReg             0x15
#define TxSelReg              0x16
#define RxSelReg							0x17
#define	RxThresholdReg				0x18
#define DemodReg							0x19
#define	MfTxReg								0x1C
#define MfRxReg								0x1D
#define	SerialSpeedReg				0x1F


// Page2
#define CRCResultReg_Hi 			0x21
#define	CRCResultReg_Lo				0x22
#define	ModWidthReg						0x24
#define	RFCfgReg							0x26
#define	GsNReg                0x27
#define	CWGsPReg              0x28
#define	ModGsPReg             0x29
#define TModeReg							0x2A
#define TPrescalerReg					0x2B
#define TReloadRegH						0x2C
#define TReloadRegL						0x2D
#define	TCounterValReg_H      0X2E
#define	TCounterValReg_L      0x2F

// Page 3: 测试/版本
#define TestSel1Reg						0x31
#define	TestSel2Reg						0x32
#define	TestPinEnReg					0x33
#define	TestPinValueReg				0x34
#define	TestBusReg						0x35
#define	AutoTestReg						0x36
#define VersionReg            0x37
#define	AnalogTestReg					0x38
#define	TestDAC1Reg						0x39
#define	TestDAC2Reg						0x3A
#define	TestADCReg            0x3B



/* 5. 指令码定义 (对应手册第72页) */
#define PCD_IDLE              0x00
#define PCD_CALCCRC           0x03
#define PCD_AUTHENT           0x0E
#define PCD_TRANSCEIVE        0x0C
#define PCD_RESETPHASE        0x0F

/* 6. 卡片(PICC)指令定义 */
#define PICC_REQIDL           0x26    // 寻天线范围内空闲状态的卡 (REQUEST Standard)
#define PICC_REQALL           0x52    // 寻天线范围内所有的卡 (REQUEST All)
#define PICC_ANTICOLL1        0x93    // 防冲突命令 (Anticollision)
#define PICC_SELECT           0x93    // 选卡命令 (Select)
#define PICC_HALT             0x50    // 停机/休眠 (Halt)

// 2. 验证密钥
#define PICC_AUTHENT_A        0x60    // 验证 A 密钥 (手册 P6)
#define PICC_AUTHENT_B        0x61    // 验证 B 密钥 (手册 P6)

// 3. 数据块操作
#define PICC_READ             0x30    // 读块 (Read - 手册 P7)
#define PICC_WRITE            0xA0    // 写块 (Write - 手册 P7)

// 4. 电子钱包 (Value Block) 操作 (手册 P7-P9)
#define PICC_INCREMENT        0xC1    // 增值：数值块加值
#define PICC_DECREMENT        0xC0    // 减值：数值块减值
#define PICC_RESTORE          0xC2    // 恢复：将块内容读入内部缓冲区
#define PICC_TRANSFER         0xB0    // 传输：将内部缓冲区内容写入目标块

/* --- 补充：指令配套的常数 (NVB/Data[0]) --- */
#define PICC_ANTICOLL_NVB     0x20    // 防冲突时发送 0x20 (代表目前有 0 个已知位)
#define PICC_SELECT_NVB       0x70    // 选卡时发送 0x70 (代表目前有 40 个已知位/完整UID)

/* 7. 状态返回值定义 */
#define MI_OK                 0
#define MI_NOTAGERR           (-1)
#define MI_ERR                (-2)


void RC522_Init(void);
int RC522_Request(uint8_t req_code, uint8_t *pTagType);
int RC522_Anticoll(uint8_t *pSnr);
void RC522_AntennaOn(void);
void RC522_AntennaOff(void);
uint8_t ReadRawRC(uint8_t addr);
void WriteRawRC(uint8_t addr,uint8_t val);
int RC522_Select(uint8_t *serNum);
void RC522_Halt(void);
#endif 