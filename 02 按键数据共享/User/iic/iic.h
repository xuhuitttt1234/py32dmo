#ifndef __IIC_H__
#define __IIC_H__
#include "py32f0xx_hal.h"  // PY32F030 HAL库头文件

// -------------------------- IIC硬件配置结构体（保留通用结构）--------------------------
typedef struct {
    GPIO_TypeDef* scl_port;  // SCL端口（GPIOA/GPIOB/GPIOC）
    uint16_t      scl_pin;   // SCL引脚
    uint32_t      scl_clk;   // SCL端口时钟
    GPIO_TypeDef* sda_port;  // SDA端口（可与SCL不同）
    uint16_t      sda_pin;   // SDA引脚
    uint32_t      sda_clk;   // SDA端口时钟（独立配置）
} IIC_HandleTypeDef;

// -------------------------- 硬件配置（仅保留PA10/SCL、PA11/SDA）--------------------------
#define IIC_Num   1  // 仅1个IIC通道

// 声明IIC句柄（PA10=SCL，PA11=SDA）
extern IIC_HandleTypeDef hiic_sht30[IIC_Num];

// -------------------------- 引脚操作宏（适配PY32F030寄存器）--------------------------
#define IIC_SCL_H(hiic)  HAL_GPIO_WritePin(hiic->scl_port, hiic->scl_pin, GPIO_PIN_SET)
#define IIC_SCL_L(hiic)  HAL_GPIO_WritePin(hiic->scl_port, hiic->scl_pin, GPIO_PIN_RESET)
#define IIC_SDA_H(hiic)  HAL_GPIO_WritePin(hiic->sda_port, hiic->sda_pin, GPIO_PIN_SET)
#define IIC_SDA_L(hiic)  HAL_GPIO_WritePin(hiic->sda_port, hiic->sda_pin, GPIO_PIN_RESET)
#define IIC_SDA_READ(hiic)  HAL_GPIO_ReadPin(hiic->sda_port, hiic->sda_pin)




#define     RCC_GPIOA_CLK_ENABLE            1
#define     RCC_GPIOB_CLK_ENABLE            2
#define     RCC_GPIOC_CLK_ENABLE            3


// -------------------------- 函数声明 --------------------------
void IIC_Init(IIC_HandleTypeDef* hiic);       // 初始化指定IIC
void IIC_delay_us(uint16_t us);               // 微秒延时
void IIC_Start(IIC_HandleTypeDef* hiic);      // 起始信号
void IIC_Stop(IIC_HandleTypeDef* hiic);       // 停止信号
uint8_t IIC_Wait_Ack(IIC_HandleTypeDef* hiic); // 等待ACK（0成功，1失败）
void IIC_Ack(IIC_HandleTypeDef* hiic);        // 发送ACK
void IIC_NAck(IIC_HandleTypeDef* hiic);       // 发送NACK
void IIC_Send_Byte(IIC_HandleTypeDef* hiic, uint8_t oneByte);  // 发送1字节
uint8_t IIC_Read_Byte(IIC_HandleTypeDef* hiic);  // 读取1字节

#endif // __IIC_H__