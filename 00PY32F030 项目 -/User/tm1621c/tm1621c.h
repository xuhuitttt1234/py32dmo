 

#ifndef __TM1621C_H
#define __TM1621C_H

#include "py32f0xx_hal.h"

typedef unsigned char uchar;
typedef unsigned int  uint;
typedef uint16_t u16;  // 新增16位类型定义

// 4COM口命令定义
#define TM1621C_SYSDIS   0x00
#define TM1621C_SYSEN    0x02
#define TM1621C_LCDOFF   0x04
#define TM1621C_LCDON    0x06
#define TM1621C_RC       0x30
#define TM1621C_BIAS     0x52    // 1/3偏压 + 4公共口
#define TM1621C_BRIGHT   0x8F    // 最大亮度

// 引脚定义
#define TM1621C_CS_PIN     GPIO_PIN_6
#define TM1621C_CS_PORT    GPIOA
#define TM1621C_WRITE_PIN  GPIO_PIN_5
#define TM1621C_WRITE_PORT GPIOA
#define TM1621C_DATA_PIN   GPIO_PIN_4
#define TM1621C_DATA_PORT  GPIOA

// 改为16位字形码
extern const uint8_t TM1621C_Smg[16];
extern const uint8_t TM1621C_Smg1[16];
// 清屏数组改为16位
extern const u16 TM1621C_Tab0[16];


 extern  const uint8_t TM1621C_Smg_Down[16];
extern 	const uint8_t TM1621C_Smg_Up[16]; 

// 函数声明（参数类型统一为u16）
void TM1621C_DelayMs(uint n);
void TM1621C_WriteDataH(uchar Data, uchar Cnt);
void TM1621C_WriteDataL(uchar Data, uchar Cnt);
void TM1621C_WriteCmd(uchar Cmd);
void TM1621C_WriteOneData(uchar Addr, u16 Data);       // 16位数据
void TM1621C_WriteAllData(uchar Addr, const u16 *p, uchar cnt); // 16位数组
void TM1621C_Init(void);
void TM1621C_ClearScreen(void);
void TM1621C_ShowNum(uint8_t pos, uint8_t num);
void TM1621C_Show7Num(uint32_t data);
void TM1621C_TestSeg(uint8_t pos, uint8_t bit);
void TM1621C_ShowTH(int16_t Temp, uint16_t Humi,  uint8_t DL);
void  TM1621C_Show_TH_V(void);
#endif