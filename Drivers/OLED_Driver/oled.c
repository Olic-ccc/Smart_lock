#include "oled.h"
#include "oledfont.c"

void OLED_WR_Byte(uint8_t data,uint8_t cmd){
	if(cmd) OLED_DC_Set();
	else {
		OLED_DC_Clr();
	}
	HAL_SPI_Transmit(&OLED_SPI_HANDLE,&data,1,100);
	while(__HAL_SPI_GET_FLAG(&hspi1, SPI_FLAG_BSY) != RESET){
	}
    
  //OLED_DC_Set(); // 恢复高电平
}

void OLED_Set_Pos(uint8_t x,uint8_t y){
	x=x+2;
	OLED_WR_Byte(0xb0+y, 0);
  OLED_WR_Byte(((x&0xf0)>>4)|0x10, 0);
  OLED_WR_Byte((x&0x0f), 0); 
}

void OLED_Clear(){
	uint8_t i,n;
	for(i = 0;i<8;i++){
		OLED_Set_Pos(0,i);
		for(n = 0;n<128;n++){
			OLED_WR_Byte(0,1);
		}
	}
}

void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr){
	uint8_t i ;
	OLED_Set_Pos(x,y);
	for(i=0;i<8;i++){
		OLED_WR_Byte(ascii_font[chr][i],1);
	}
	
	OLED_Set_Pos(x,y+1);
	for(i=0;i<8;i++){
		 OLED_WR_Byte(ascii_font[chr][i+8],1);
	}
}

void OLED_ShowString(uint8_t x,uint8_t y,char*chr){
	uint8_t j=0;
	while(chr[j]!='\0'){
		OLED_ShowChar(x,y,chr[j]);
		x+=8;
		if(x>120){
			x=0;
			y+=2;
		}
		j++;
	}
}

void OLED_Init(){
	  OLED_RES_Set();
    HAL_Delay(100);
    OLED_RES_Clr();
    HAL_Delay(200);
    OLED_RES_Set();

   OLED_WR_Byte(0xAE,0); // 关闭显示
    OLED_WR_Byte(0x02,0); // 列起始低地址
    OLED_WR_Byte(0x10,0); // 列起始高地址
    OLED_WR_Byte(0x40,0); // 起始行
    OLED_WR_Byte(0x81,0); // 对比度
    OLED_WR_Byte(0xCF,0); 
    OLED_WR_Byte(0xA1,0); // 段重定向
    OLED_WR_Byte(0xC8,0); // 扫描方向
    OLED_WR_Byte(0xA6,0); // 正常显示
    OLED_WR_Byte(0xA8,0); // 多路复用
    OLED_WR_Byte(0x3F,0); 
    OLED_WR_Byte(0xD3,0); // 显示偏移
    OLED_WR_Byte(0x00,0); 
    OLED_WR_Byte(0xD5,0); // 时钟分频
    OLED_WR_Byte(0xF0,0); 
    OLED_WR_Byte(0xD9,0); // 预充电
    OLED_WR_Byte(0xF1,0); 
    OLED_WR_Byte(0xDA,0); // COM硬件配置
    OLED_WR_Byte(0x02,0); 
    OLED_WR_Byte(0xDB,0); // VCOMH
    OLED_WR_Byte(0x40,0); 
 
   OLED_WR_Byte(0xAD,0); // 设置电荷泵控制
    OLED_WR_Byte(0x8B,0); // 0x8B 代表开启内部 DC-DC 电源 (SH1106专用)
    OLED_WR_Byte(0xAF,0); // 开启显示
    
    OLED_Clear();
}

