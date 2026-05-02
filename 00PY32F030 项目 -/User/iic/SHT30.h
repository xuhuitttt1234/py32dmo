#ifndef __SHT30_H__
#define __SHT30_H__

#include "py32f0xx_hal.h" 
#include "iic.h"       // 包含IIC底层头文件
//#include "delay.h"     // 包含延时头文件

// -------------------------- SHT30核心宏定义 --------------------------
#define SHT30_ADDR_DEFAULT  0x44    // SHT30默认IIC地址（ADDR接GND=0x44，接VDD=0x45）
#define SHT30_CMD_MEAS_HIGH 0x2C06 // 单次高精度测量命令（推荐）
#define POLYNOMIAL_CXDZ     0x31    // CRC校验多项式（X^8 + X^5 + X^4 + 1）

typedef struct
{
	
	 uint8_t sta;
   int temp;
	 uint16_t humi;
       

}RHT_t;

extern RHT_t RHT[10];

//extern int temp_arr ;  // 10个传感器的温度（×10）
//extern uint16_t humi_arr ;  // 10个传感器的湿度（×10）
//extern uint8_t ret_arr   ;    // 10个传感器的读取状态（0成功，1失败）

// -------------------------- 函数声明（增加IIC句柄参数）--------------------------
void SHT30_Init(IIC_HandleTypeDef* hiic);                          // 初始化指定IIC总线的SHT30
uint8_t SHT3X_CRC(uint8_t *data, uint8_t len);                                    // CRC校验函数
void SHT30_CMD(IIC_HandleTypeDef* hiic, uint8_t dev_addr, uint16_t cmd);     // 发送SHT30命令（指定IIC句柄+设备地址）
uint8_t SHT30_Read_Humiture(IIC_HandleTypeDef* hiic, uint8_t dev_addr, int *temp, uint16_t *humi); // 读取温湿度

void SHT30_All_Init(void);
void SHT30_Read_All(void);






#endif // __SHT30_H__