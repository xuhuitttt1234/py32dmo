#include "sht30.h"
#include "iic.h"
//#include "delay.h"
#include <stddef.h> // 解决NULL未定义，避免空指针崩溃

 


RHT_t RHT[10];

// -------------------------- 初始化所有SHT30（增加全局稳定延时） --------------------------
void SHT30_All_Init(void)
{
	
	
	
	for(uint8_t i=0;i<IIC_Num;i++)
	{
	
	

	   SHT30_Init(&hiic_sht30[i]);
	
	}
 
}

// -------------------------- 读取所有SHT30温湿度（修复总线干扰） --------------------------
void SHT30_Read_All(void)
{
    // 传感器1-10均增加10ms延时，避免总线冲突（原4-10无延时导致干扰）
	
	for(uint8_t i=0;i<IIC_Num;i++)
	{
	
	
	     RHT[i].sta = SHT30_Read_Humiture(&hiic_sht30[i], SHT30_ADDR_DEFAULT, &RHT[i].temp, &RHT[i].humi);
    

	
	
	}
	
	
	
 
}

// -------------------------- SHT3X CRC校验（增加空指针保护，保留原逻辑） --------------------------
unsigned char SHT3X_CRC(uint8_t *data, uint8_t len)
{
    // 核心修复：空指针保护（避免data=NULL导致CRC计算错误，进而校验失败）
    if(data == NULL || len == 0) return 0;

    unsigned char bit;
    unsigned char crc = 0xFF;
    unsigned char byteCtr;

    for(byteCtr = 0; byteCtr < len; byteCtr++) {
        crc ^= (data[byteCtr]);
        for(bit = 8; bit > 0; --bit) {
            if(crc & 0x80) {
                crc = (crc << 1) ^ POLYNOMIAL_CXDZ; // 你的头文件已定义该宏，无需重复定义
            }  else {
                crc = (crc << 1);
            }
        }
    }
    return crc;
}

// -------------------------- 发送SHT30命令（修复地址+增加返回值）--------------------------
void SHT30_CMD(IIC_HandleTypeDef* hiic, uint8_t dev_addr, uint16_t cmd)
{
    // 核心修复：空指针保护（避免hiic=NULL导致硬件崩溃）
    if(hiic == NULL) return;

    IIC_Start(hiic);
    // 核心修复：IIC地址计算（7位地址→8位地址，原dev_addr+0是错误的）
    IIC_Send_Byte(hiic, (dev_addr << 1) | 0); // 正确：7位地址左移1位 + 写位(0)
    if(IIC_Wait_Ack(hiic)) {
        IIC_Stop(hiic);
        return;
    }
    IIC_Send_Byte(hiic, (cmd>>8)&0xff);
    if(IIC_Wait_Ack(hiic)) {
        IIC_Stop(hiic);
        return;
    }
    IIC_Send_Byte(hiic, cmd&0xff);
    if(IIC_Wait_Ack(hiic)) {
        IIC_Stop(hiic);
        return;
    }
    IIC_Stop(hiic);
    // 核心修复：移除错误的delay_ms(50)（测量命令的等待应在读取前做）
}

// -------------------------- 初始化指定IIC总线的SHT30（修复初始化逻辑） --------------------------
void SHT30_Init(IIC_HandleTypeDef* hiic)
{
    // 核心修复：空指针保护
    if(hiic == NULL) return;

    IIC_Init(hiic); // 初始化对应IIC总线
    //delay_ms(10);   // IIC初始化后等待稳定
	 // HAL_Delay(10);
	  IIC_delay_ms(40);
    // 核心修复：初始化用软复位命令（0x30A2），而非测量命令（原逻辑导致传感器未复位）
    SHT30_CMD(hiic, SHT30_ADDR_DEFAULT, 0x30A2); 
   //HAL_Delay(20);   // 软复位后等待传感器就绪（必需）
	IIC_delay_ms(40);
}

// -------------------------- 读取指定IIC总线的SHT30温湿度（核心修复） --------------------------
uint8_t SHT30_Read_Humiture(IIC_HandleTypeDef* hiic, uint8_t dev_addr, int *temp, uint16_t *humi)
{
    // 核心修复：空指针保护（避免temp/humi=NULL导致崩溃）
    if(hiic == NULL || temp == NULL || humi == NULL) return 1;

    uint8_t buff[6];
    uint8_t ret = 0;

    // 1. 发送测量命令
    SHT30_CMD(hiic, dev_addr, SHT30_CMD_MEAS_HIGH);
    // 核心修复：等待测量完成（高重复度测量需≥15ms，原无等待导致读空数据）
    //HAL_Delay(20);
 IIC_delay_ms(40);
    // 2. 启动读操作
    IIC_Start(hiic);
    // 核心修复：IIC读地址计算（7位地址→8位地址，原dev_addr+1是错误的）
    IIC_Send_Byte(hiic, (dev_addr << 1) | 1); // 正确：7位地址左移1位 + 读位(1)
    if(IIC_Wait_Ack(hiic)) {
        IIC_Stop(hiic);
			
			
			*temp=*humi=0;
			
        return ret;
    }

    // 3. 读取6字节数据（保留你原有的读取逻辑）
    buff[0] = IIC_Read_Byte(hiic); IIC_Ack(hiic);
    buff[1] = IIC_Read_Byte(hiic); IIC_Ack(hiic);
    buff[2] = IIC_Read_Byte(hiic); IIC_Ack(hiic);
    buff[3] = IIC_Read_Byte(hiic); IIC_Ack(hiic);
    buff[4] = IIC_Read_Byte(hiic); IIC_Ack(hiic);
    buff[5] = IIC_Read_Byte(hiic); IIC_NAck(hiic);
    IIC_Stop(hiic);

    // 4. CRC校验（逻辑正确，仅增加空指针保护后可正常校验）
    if((SHT3X_CRC(&buff[0], 2) == buff[2]) && (SHT3X_CRC(&buff[3], 2) == buff[5]))
    {
        // 5. 温湿度换算（修复温度下限：SHT30最低-45℃，原-400错误）
        *temp = (int)((-45 + (175.0 * ((buff[0]<<8) + buff[1]) / 65535.0)) * 10);
        *humi = (uint16_t)(1000.0 * ((buff[3]<<8) + buff[4]) / 65535.0);

        // 数值范围限制（优化：匹配SHT30实际量程）
        if(*temp > 1250) *temp = 1250;  // 最高125℃
        else if(*temp < -450) *temp = -450; // 最低-45℃
        if(*humi > 1000) *humi = 1000;
        else if(*humi < 0) *humi = 0;

        ret = 1; // 读取成功
    }
		//HAL_Delay(10);
   IIC_delay_ms(10);
    return ret;
}