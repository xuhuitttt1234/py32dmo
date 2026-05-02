#include "uart_Proc.h"
#include <string.h>
#include "usart/bsp_usart.h"
#include "Sysrun/Sysrun.h"
//TX：5A 10 00 43 01 01 00 01 FF 07 06 01 16 00 00 16
//TX：5A 10 00 43 01 01 00 01 FF 07 06 02 00 00 00 16
 uint8_t tx_buf[16]={0x5A,0x10,0x00,0x53,0x01,0x01,0x00,0x01,0xFF,0x00,0x06,0x01,0x16,0x00,0x00,0x16};
 
 volatile  uint8_t RF_Addr=1;
 
 uint8_t com_data[2]={0x58,0xAA};
 //DB CA 通讯地址 03  DATA  crc1 crc2
  uint8_t SW_Dat[20]={0xDB,0xCA,0X01,03  };
 
 
 DL_t  DL;
 DA_t  DA=
				 {
					 .adr=1,
				   .temp=25
				 };
const unsigned short int wCRCTalbeAbs[] =
{
    0x0000, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401,
    0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400,
};

unsigned short int CRC16(unsigned char *pchMsg, uint16_t wDataLen)
{
    unsigned short int wCRC = 0xFFFF;
    unsigned short int i;
    unsigned char chChar;
    for (i = 0; i < wDataLen; i++)
    {
        chChar = *pchMsg++;
        wCRC = wCRCTalbeAbs[(chChar ^ wCRC) & 15] ^ (wCRC >> 4);
        wCRC = wCRCTalbeAbs[((chChar >> 4) ^ wCRC) & 15] ^ (wCRC >> 4);
    }
    return wCRC;
}
 
 
 void RW_RF_Adr(fAdr_t fAd, uint8_t adr)
{
    // 1. 填充功能码和地址到指定位置
    tx_buf[11] = fAd;   // 功能码位置
    tx_buf[12] = adr;   // RF地址位置

    // 2. 只计算一次CRC16，避免重复计算
    unsigned short int crc_result = CRC16(tx_buf, 13);  // 计算前13个字节的CRC16

    // 3. 将CRC结果拆分为高8位和低8位填充到数组
    tx_buf[13] = crc_result & 0xFF; // CRC低8位
    tx_buf[14] = (crc_result >> 8) & 0xFF;          // CRC高8位
    // tx_buf[15] 保持原有值（根据业务逻辑可调整）

    // 4. 发送16字节数据并重启DMA接收
  //  UART_Send_Data(tx_buf, 16);
   // UART_DMA_StartReceive();  // 重启接收
}
 
//RX：A5 10 00 43 01 00 00 00 80 07 00 01 00 B0 C1 16
//RX：A5 10 00 43 01 00 00 00 80 07 00 02 16 31 FF 16 
 void RW_DA_Recv(uint8_t *data)
 
 {
       if   ( uart1.rx_len!=0x8||data[0]!=0xDB||data[1]!=0xCA)
			 {
			     return;
			 
			 }
			 if   (  data[2]!=DA.adr)
			 {
			     return;
			 
			 }
			 
			 
			 if   (  (data[6]|(data[7]<<8))!=CRC16(data,6))
			 {
			     return;
			 
			 }
			 
			 
			 if(data[3]==0x03)//查询
			 {
			 
						 //			Xx1 xx2   继电器状态
			//xx3 xx4	线路1-电流（mA）
			//xx5 xx6	线路1-功率（W）实际值的10倍
			//Xx7 xx8  线路电压（V）实际值的10倍
			//Xx9 xx10  温度（℃）实际值的10倍
						 
						 SW_Dat[2]=DA.adr;
						 SW_Dat[3]=3;
						 SW_Dat[4]=0;
						 SW_Dat[5]=HAL_GPIO_ReadPin( GPIOA,GPIO_PIN_2);
						 SW_Dat[6]=((uint16_t)(DL.C1*1000))>>8;
						 SW_Dat[7]=(uint8_t) (DL.C1*1000 );
						 SW_Dat[8]=((uint16_t) (DL.P1*10))>>8;
						 SW_Dat[9]=(uint16_t) (DL.P1*10);
						 SW_Dat[10]=((uint16_t) (DL.V1*10))>>8;
						 SW_Dat[11]=(uint16_t) (DL.V1*10);
						 SW_Dat[12]=DA.temp>>8;
						 SW_Dat[13]=DA.temp;
						 SW_Dat[14]=CRC16(SW_Dat,14);
							SW_Dat[15]=CRC16(SW_Dat,14)>>8;
						 UART_Send_Data(&uart1, SW_Dat, 16);
			 
			 }
			 
			 else if  (data[3]==0x06)//控制
				 
			 {
				 
				      HAL_GPIO_WritePin(GPIOA,GPIO_PIN_2, (GPIO_PinState)data[5]);
			       SW_Dat[2]=DA.adr;
						 SW_Dat[3]=6;
						 SW_Dat[4]=0;
						 SW_Dat[5]=data[5];				 
				     SW_Dat[6]=CRC16(SW_Dat,6);
						 SW_Dat[7]=CRC16(SW_Dat,6)>>8;
						  
						 UART_Send_Data(&uart1, SW_Dat, 8);
			 
			 
			 
			 
			 
			 }
			 
			 
			 
			  
			 
			 

       
 
 
 }
 
 
 uint8_t MAX_C=20;
 
// 10A和20A是指测量最大电流，模块上区别在于电流采样电阻，其他都一样;
 //10A为0.003R，电流系数为0.333;20A为0.001R，电流系数为1;20A的模块
 //实际芯片可以采集最大30A的电流，但是模块太小无法承受这么大的电流。
 
 void DLJC_Recv(uint8_t*data)
 {
 
    uint8_t i=0,check_num=0;
//	 uint32_t count=88;
//	 uint32_t V_REG=0,P_REG=0,PF_COUNT=0;
//	int32_t C_REG=0;
//	double V1=0,C1=0,P1=0,P2=0,P3=0,E_con=0;
	
	//printf("\r\nRaW_data:");
	for(i=0;i<22;i++)//求和，用来计算校验码
	{
		DL.count=DL.count+data[i];
	//	printf("%02X ",data[i]);
	}
	//printf("%02X\r\n",data[22]);
	check_num=~(DL.count&0xFF);//取最后一个字节，然后按位取反
	//printf("\r\nChecknum=%02X;Data_num=%02X\r\n",check_num,USART2_RX_BUF[22]);
//	if(check_num==data[22])//校验数据是正确
	{
		//printf("Check_OK\r\n");
		DL.C_REG=data[3]*65536+data[2]*256+data[1];//计算电流寄存器
		if(data[3]&0x80)//高字节的最高位如果为1，说明电流为负数
		{
			DL.C_REG=-(16777216-DL.C_REG);
		}
		if(MAX_C==10)//电流最大值模块类型，你购买的是10A还是20A模块
		{
			DL.C1=DL.C_REG*1.218/(305978*3);//计算有效电流
		}
		else
		{
			DL.C1=DL.C_REG*1.218/(305978);//计算有效电流
		}
		
		DL.V_REG=data[6]*65536+data[5]*256+data[4];//计算电压寄存器
		DL.V1=DL.V_REG*1.218*1950.51/37734390;//计算有效电压
		
		DL.P2=DL.V1*DL.C1;//P2为视在功率，视在功率=有效电压*有效电流
		
		DL.P_REG=data[12]*65536+data[11]*256+data[10];//计算有功功率寄存器
		if(data[12]&0x80)//高字节的最高位如果为1，说明有功功率为负数
		{
			DL.P_REG=-(16777216-DL.P_REG);
		}
		if(MAX_C==10)//电流最大值模块类型，你购买的是10A还是20A模块
		{
			DL.P1=DL.P_REG*1.218*1.218*1950.51/5411610;//计算有功功率/
		}
		else
		{
			DL.P1=DL.P_REG*1.218*1.218*1950.51/1803870;//计算有功功率
		}
		if(DL.P2!=0)
			DL.P3=DL.P1/DL.P2;//计算功率因数；功率因数=有功功率/视在功率
		
		DL.PF_COUNT=data[15]*65536+data[14]*256+data[13];//计算已用电量脉冲数
		if(MAX_C==10)//电流最大值模块类型，你购买的是10A还是20A模块
		{
			DL.E_con=DL.PF_COUNT/16051.896;//计算已用电量，16051.896为固定值，和选购的量程有关
		}
		else
		{
			DL.E_con=DL.PF_COUNT/5350.632;//计算已用电量，5350.632为固定值，和选购的量程有关
		}
		//printf("C=%0.3fA;V=%0.2fV;P1=%0.2fW;P2=%0.2fW;P3=%0.1f;E_con=%0.4fkWh\r\n",C1,V1,P1,P2,P3,E_con);
	}
//	else
	{
		//printf("Check Error\r\n");//校验数据有误，校验数据出错
	}
 
 
 
 
 
 }
 
 
 
 
 
 void  Send_tx_DLJK(void)
 {
 
            UART_Send_Data(&uart2, com_data, 2); 
 
 }
