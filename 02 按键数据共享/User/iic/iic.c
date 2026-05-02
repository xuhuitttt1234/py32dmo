#include "iic.h"
#include <stddef.h>
#include "py32f0xx_hal.h" 

// -------------------------- 单个IIC句柄配置（PA10=SCL，PA11=SDA）--------------------------
IIC_HandleTypeDef hiic_sht30[IIC_Num] = {
    // 仅1个传感器：GPIOA10(SCL)/GPIOA11(SDA)（数组下标0）
    {
        .scl_port = GPIOA, 
        .scl_pin = GPIO_PIN_10, 
        .scl_clk = RCC_GPIOA_CLK_ENABLE,  // PY32F030 GPIOA时钟宏
        .sda_port = GPIOA, 
        .sda_pin = GPIO_PIN_11, 
        .sda_clk = RCC_GPIOA_CLK_ENABLE   // PY32F030 GPIOA时钟宏
    }
};

// -------------------------- 时序配置宏（适配PY32F030@48MHz）--------------------------
#define IIC_SHORT_DELAY_US    1   // 短延时（如ACK检测）
#define IIC_LONG_DELAY_US     20  // 长延时（如起始/停止/数据锁存）
#define IIC_ACK_TIMEOUT_CNT   250 // ACK超时计数（约1ms）

// PY32F030微秒延时（48MHz主频适配）
void IIC_delay_us(uint16_t us)
{
    uint32_t ticks = (HAL_RCC_GetHCLKFreq() / 1000000) * us;
    for(; ticks > 0; ticks--)
    {
        __NOP(); __NOP(); __NOP(); __NOP();
    }
}
void IIC_delay_ms(uint16_t ms)
{
    // 计算总的延时节拍数：(系统时钟频率/1000000) = 每微秒的节拍数 
    // 乘以 1000*ms 转换为毫秒级总节拍数
    uint32_t ticks = (HAL_RCC_GetHCLKFreq() / 1000000) * 1000 * ms;
    
    // 循环执行NOP指令消耗节拍，实现延时
    for(; ticks > 0; ticks--)
    {
        __NOP(); __NOP(); __NOP(); __NOP();
    }
}
// 初始化指定IIC（适配PY32F030 HAL库）
void IIC_Init(IIC_HandleTypeDef* hiic)
{
//   /* ========== 第一步：解锁备份域 + 禁用LSE（纯寄存器操作） ========== */
//  // 1. 使能PWR时钟（解锁备份域必须）
//  RCC->APB1ENR |= RCC_APB1ENR_PWREN;
//  // 2. 解锁备份域（PY32F030备份域保护位）
//  PWR->CR |= PWR_CR_DBP;
//  // 3. 禁用LSE振荡器（直接操作RCC备份域寄存器）
//  RCC->BDCR &= ~RCC_BDCR_LSEON;
//  // 4. 等待LSE完全关闭
//  while((RCC->BDCR & RCC_BDCR_LSERDY) != 0);
//  // 5. 清除LSE旁路位，彻底释放PA10
//  RCC->BDCR &= ~RCC_BDCR_LSEBYP;

//  /* ========== 第二步：确保系统时钟为HSI（避免依赖LSE/HSE） ========== */
//  // 1. 使能HSI
//  RCC->CR |= RCC_CR_HSION;
//  while((RCC->CR & RCC_CR_HSIRDY) == 0);
//  // 2. 切换系统时钟到HSI
//  RCC->CFGR &= ~RCC_CFGR_SW;  // 清除原有时钟选择
//  RCC->CFGR |= RCC_CFGR_SW_0; // 选择HSI作为系统时钟
//  while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_0);

//  /* ========== 第三步：复位GPIOA + 禁用USART1（释放PA10） ========== */
//  // 1. 复位GPIOA
//  RCC->IOPENR |= RCC_IOPENR_GPIOAEN; // 使能GPIOA时钟
//  RCC->IOPRSTR |= RCC_IOPRSTR_GPIOARST; // 复位GPIOA
//  RCC->IOPRSTR &= ~RCC_IOPRSTR_GPIOARST; // 释放复位
	

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 1. 使能SCL/SDA端口时钟（PY32F030时钟使能方式）
    if(hiic->scl_clk == RCC_GPIOA_CLK_ENABLE) __HAL_RCC_GPIOA_CLK_ENABLE();
    if(hiic->sda_clk == RCC_GPIOA_CLK_ENABLE) __HAL_RCC_GPIOA_CLK_ENABLE();
    if(hiic->scl_clk == RCC_GPIOB_CLK_ENABLE) __HAL_RCC_GPIOB_CLK_ENABLE();
    if(hiic->sda_clk == RCC_GPIOB_CLK_ENABLE) __HAL_RCC_GPIOB_CLK_ENABLE();

    // 2. 配置SCL：开漏输出+上拉+高速
    GPIO_InitStruct.Pin = hiic->scl_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;  // 开漏输出（IIC必需）
    GPIO_InitStruct.Pull = GPIO_PULLUP;          // 上拉电阻
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(hiic->scl_port, &GPIO_InitStruct);

    // 3. 配置SDA：开漏输出+上拉+高速
    GPIO_InitStruct.Pin = hiic->sda_pin;
    HAL_GPIO_Init(hiic->sda_port, &GPIO_InitStruct);

    // 4. 总线空闲状态：SCL/SDA置高
    IIC_SCL_H(hiic);
    IIC_SDA_H(hiic);
}

// 发送起始信号（SCL高→SDA高→低）
void IIC_Start(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return;

    IIC_SDA_H(hiic);
    IIC_SCL_H(hiic);
    IIC_delay_us(IIC_LONG_DELAY_US);

    IIC_SDA_L(hiic);  // SDA拉低（起始信号）
    IIC_delay_us(IIC_LONG_DELAY_US);

    IIC_SCL_L(hiic);  // 拉低SCL，准备发数据
}

// 发送停止信号（SCL低→SDA低→高）
void IIC_Stop(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return;

    IIC_SCL_L(hiic);
    IIC_SDA_L(hiic);
    IIC_delay_us(IIC_LONG_DELAY_US);

    IIC_SCL_H(hiic);
    IIC_delay_us(IIC_LONG_DELAY_US);

    IIC_SDA_H(hiic);  // 释放总线（停止信号）
    IIC_delay_us(IIC_LONG_DELAY_US);
}

// 等待ACK（返回0成功，1超时）
uint8_t IIC_Wait_Ack(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return 1;

    uint8_t ucErrTime = 0;
    IIC_SDA_H(hiic);  // 释放SDA，等从机ACK
    IIC_delay_us(IIC_SHORT_DELAY_US);

    IIC_SCL_H(hiic);
    IIC_delay_us(IIC_SHORT_DELAY_US);

    while(IIC_SDA_READ(hiic))  // 等待SDA拉低
    {
        ucErrTime++;
        if(ucErrTime > IIC_ACK_TIMEOUT_CNT)  // 超时判断
        {
            IIC_Stop(hiic);
            return 1;  // 超时失败
        }
        IIC_delay_us(1);
    }
    IIC_SCL_L(hiic);  // 拉低SCL，结束ACK检测
    return 0;         // 成功
}

// 发送ACK（拉低SDA）
void IIC_Ack(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return;

    IIC_SCL_L(hiic);
    IIC_SDA_L(hiic);  // 拉低SDA表示ACK
    IIC_delay_us(IIC_SHORT_DELAY_US);

    IIC_SCL_H(hiic);
    IIC_delay_us(IIC_SHORT_DELAY_US);

    IIC_SCL_L(hiic);
}

// 发送NACK（释放SDA）
void IIC_NAck(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return;

    IIC_SCL_L(hiic);
    IIC_SDA_H(hiic);  // 释放SDA表示NACK
    IIC_delay_us(IIC_SHORT_DELAY_US);

    IIC_SCL_H(hiic);
    IIC_delay_us(IIC_SHORT_DELAY_US);

    IIC_SCL_L(hiic);
}

// 发送1字节（高位先行）
void IIC_Send_Byte(IIC_HandleTypeDef* hiic, uint8_t oneByte)
{
    if(hiic == NULL) return;

    uint8_t t;
    IIC_SCL_L(hiic);  // 拉低SCL，准备发送

    for(t = 0; t < 8; t++)
    {
        // 发送当前最高位
        if((oneByte & 0x80) == 0x80) IIC_SDA_H(hiic);
        else                        IIC_SDA_L(hiic);

        oneByte <<= 1;  // 左移，准备下一位
        IIC_delay_us(IIC_SHORT_DELAY_US);

        IIC_SCL_H(hiic);  // 高电平锁存数据
        IIC_delay_us(IIC_SHORT_DELAY_US);

        IIC_SCL_L(hiic);  // 拉低，准备下一位
        IIC_delay_us(IIC_SHORT_DELAY_US);
    }
}

// 读取1字节（高位先行）
uint8_t IIC_Read_Byte(IIC_HandleTypeDef* hiic)
{
    if(hiic == NULL) return 0;

    uint8_t i, reData = 0;
    IIC_SDA_H(hiic);  // 释放SDA，准备接收

    for(i = 0; i < 8; i++)
    {
        IIC_SCL_L(hiic);
        IIC_delay_us(IIC_SHORT_DELAY_US);

        IIC_SCL_H(hiic);  // 高电平读取数据
        reData <<= 1;     // 左移，腾出低位
        if(IIC_SDA_READ(hiic)) reData++;  // 读取当前位

        IIC_delay_us(IIC_SHORT_DELAY_US);
    }
    IIC_SCL_L(hiic);
    return reData;
}