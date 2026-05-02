 

#include "tm1621c.h"
#include "sht30.h"
#define TM1621C_NOP()    do{__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();}while(0)

 


// 下排数码位（pos0~2）字形码（最终修正版）
// 下排数码位（pos0~2）字形码（数字1=0x06，全量校验正确）
// 下排数码位（pos0~2）字形码（数字5/6修正）
const uint8_t TM1621C_Smg_Down[16] = {
    0xDF, 0x06, 0x6B, 0x2F, 0x36, 0x3D, 0x7D, 0x07,
    0x7F, 0x3F, 0xEF, 0xFC, 0xD9, 0x7E, 0xF9, 0xA9
};

// 上排数码位（pos3~6）字形码（数字5/6修0X正）
const uint8_t TM1621C_Smg_Up[16] = {
    0xFB, 0x60, 0xD6, 0xF4, 0x6C, 0xBD, 0xBE, 0xE0,
    0xFE, 0xFC, 0xEF, 0x3E, 0x9B, 0x77, 0x9F, 0x1F
};


const uint8_t TM1621C_Smg[16]  = {0xfa,0x60,0xd6,0xf4,0x6c,0xbc,0xbe,0xe0,0xfe,0xfc,0x77,0x7c,0x39,0x5e,0x79,0x71};
const uint8_t TM1621C_Smg1[16] = {0x5f,0x06,0x6d,0x2f,0x36,0x3b,0x7b,0x0e,0x7f,0x3f,0x77,0x7c,0x39,0x5e,0x79,0x71};
 

// 延时函数
void TM1621C_DelayMs(uint n)
{
    IIC_delay_ms(n);
}

// 高位写入
void TM1621C_WriteDataH(uchar Data, uchar Cnt)
{
    uchar i;
    for(i = 0; i < Cnt; i++)
    {
        HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_RESET);
        if(Data & 0x80)
            HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_SET);
        else
            HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_RESET);
        TM1621C_NOP();
        TM1621C_NOP();
        HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_SET);
        Data <<= 1;
    }
    HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_RESET);
}

// 低位写入
void TM1621C_WriteDataL(uchar Data, uchar Cnt)
{
    uchar i;
    for(i = 0; i < Cnt; i++)
    {
        HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_RESET);
        if(Data & 0x01)
            HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_SET);
        else
            HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_RESET);
        TM1621C_NOP();
        TM1621C_NOP();
        HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_SET);
        Data >>= 1;
    }
    HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_RESET);
}

// 写命令
void TM1621C_WriteCmd(uchar Cmd)
{
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_RESET);
    TM1621C_NOP();
    TM1621C_WriteDataH(0x80, 4);
    TM1621C_WriteDataH(Cmd, 8);
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_SET);
    TM1621C_NOP();
}

// 写单个16位数据：先写低8位，再写高8位！
void TM1621C_WriteOneData(uchar Addr, u16 Data)
{
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_RESET);
    TM1621C_WriteDataH(0xa0, 3);    // 数据标志 101
    TM1621C_WriteDataH(Addr << 2, 6); // 6位地址
    
    // ? 先写低8位（bit0~7，对应 SEG0~SEG7，驱动 0/1/2 位）
    TM1621C_WriteDataL(Data & 0xFF, 8);
    // ? 再写高8位（bit8~15，对应 SEG8~SEG15，驱动 3~7 位）
    TM1621C_WriteDataH((Data >> 8) & 0xFF, 8);
    
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_SET);
    TM1621C_NOP();
}
// 连续写16位数据：先写低8位，再写高8位！
void TM1621C_WriteAllData(uchar Addr, const u16 *p, uchar cnt)
{
    uchar i;
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_RESET);
    TM1621C_WriteDataH(0xa0, 3);
    TM1621C_WriteDataH(Addr << 2, 6);
    for(i = 0; i < cnt; i++)
    {
        u16 Data = p[i];
        // ? 先写低8位
        TM1621C_WriteDataL(Data & 0xFF, 8);
        // ? 再写高8位
        TM1621C_WriteDataH((Data >> 8) & 0xFF, 8);
    }
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_SET);
    TM1621C_NOP();
}

// GPIO初始化
static void TM1621C_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = TM1621C_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TM1621C_CS_PORT, &GPIO_InitStruct);
    GPIO_InitStruct.Pin = TM1621C_WRITE_PIN;
    HAL_GPIO_Init(TM1621C_WRITE_PORT, &GPIO_InitStruct);
    GPIO_InitStruct.Pin = TM1621C_DATA_PIN;
    HAL_GPIO_Init(TM1621C_DATA_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(TM1621C_CS_PORT, TM1621C_CS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TM1621C_WRITE_PORT, TM1621C_WRITE_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TM1621C_DATA_PORT, TM1621C_DATA_PIN, GPIO_PIN_SET);
}

// 初始化
void TM1621C_Init(void)
{
    TM1621C_GPIO_Init();
    TM1621C_NOP();
    IIC_delay_ms(5);

    TM1621C_WriteCmd(TM1621C_SYSDIS);
    IIC_delay_ms(1);
    TM1621C_WriteCmd(TM1621C_BIAS);
    TM1621C_WriteCmd(TM1621C_RC);
    IIC_delay_ms(1);
    TM1621C_WriteCmd(TM1621C_BRIGHT);
    IIC_delay_ms(1);
    TM1621C_WriteCmd(TM1621C_SYSEN);
    TM1621C_WriteCmd(TM1621C_LCDON);
    IIC_delay_ms(2);

    TM1621C_ClearScreen();
}

// 清屏
void TM1621C_ClearScreen(void)
{
   // TM1621C_WriteAllData(0, TM1621C_Tab0, 16);
}

// ? 显示数字：支持 pos 0~6（7个数码位）
void TM1621C_ShowNum(uint8_t pos, uint8_t num)
{
    if(pos > 6 || num > 15) return; // 7个数码位：0~6
    uint8_t addr = pos * 2; // 地址步长=2：0x00,0x02,0x04,0x06,0x08,0x0A,0x0C
    TM1621C_WriteOneData(addr, TM1621C_Smg[num]);
}

// ? 7位数字显示函数（直接显示 "1234567"）
void TM1621C_Show7Num(uint32_t data)
{
    uint8_t num0 = (data / 1000000) % 10;
    uint8_t num1 = (data / 100000) % 10;
    uint8_t num2 = (data / 10000) % 10;
    uint8_t num3 = (data / 1000) % 10;
    uint8_t num4 = (data / 100) % 10;
    uint8_t num5 = (data / 10) % 10;
    uint8_t num6 = data % 10;

    TM1621C_ShowNum(0, num0); // 位1
    TM1621C_ShowNum(1, num1); // 位2
    TM1621C_ShowNum(2, num2); // 位3
    TM1621C_ShowNum(3, num3); // 位4
    TM1621C_ShowNum(4, num4); // 位5
    TM1621C_ShowNum(5, num5); // 位6（红框）
    TM1621C_ShowNum(6, num6); // 位7（红框）
}

// 在 tm1621c.c 中替换原有 TestSeg 函数
void TM1621C_TestSeg(uint8_t pos, uint8_t bit)
{
    if(pos > 6 || bit > 15) return; // pos0~6（7个数码位），bit0~15（16个段脚）
    uint8_t addr = pos * 2;
    u16 test_data = 0;
    
    // ? 核心逻辑：分位赋值段脚
    if(pos <= 2) {
        // 0/1/2位 → 只用低8位（bit0~7），高8位清零
        test_data = (1 << bit) & 0x00FF;
    } else {
        // 3~6位 → 只用高8位（bit8~15），低8位清零
        // 注意：bit8~15 对应 3~6位的段脚，传参时 bit 直接写 8~15
        test_data = (1 << bit) & 0xFF00;
    }
    
    TM1621C_WriteOneData(addr, test_data);
}
// ? 图标位显示（pos=7）
void TM1621C_ShowIcon(uint8_t icon)
{
    uint8_t addr = 7 * 2; // 图标位地址：0x0E
    TM1621C_WriteOneData(addr, icon);
}




void TM1621C_ShowTH(int16_t Temp, uint16_t Humi,  uint8_t DL)
{

		  
		 uint8_t  fuhao=Temp>0?0:0x20;
	
      // DL=0xC2|0X01;//0XCF
	   switch(DL)
		 {
		 
			 case 0:DL=0xC2   ;        break;
			 case 1:DL=0xC2|0X08  ;   break;
			 case 2:DL=0xC2|0X0C   ;  break;
			 case 3:DL=0xC2|0X0D    ; break;
		 
		 
		 }
	
	
		TM1621C_WriteOneData(14, ( (0x80|fuhao) <<8)| DL);//高8位温度符号  0x80是温度图标    低8位 图标
   TM1621C_WriteOneData(18,  0x01|TM1621C_Smg_Up[(abs(Temp))/100]);//温度百位        温度符号0x01
  
          uint8_t chai=TM1621C_Smg1[(abs(Temp))%10]|0x80;//温度个位
 		 TM1621C_WriteOneData(26,(chai&0xf0)<<8| TM1621C_Smg[(abs(Temp))/10%10]);//高8位  上右第1部分s7   7FGE    低8位  上右  温度十位 
  		 TM1621C_WriteOneData(12, DL<<8|(chai<<4&0xf0));//低8位  温度个位   第1部分7ABCD	  高8位图标
			 		
				


	
 		 TM1621C_WriteOneData(2, (TM1621C_Smg_Up[Humi/100]&0xfe)<<8);//下右   第3位
		 TM1621C_WriteOneData(0, TM1621C_Smg_Up[Humi/10%10]<<8|TM1621C_Smg_Down[Humi%10]|0x80 );//  高8位 下右2           低8位  下右   第1位



}



void  TM1621C_Show_TH_V(void)
{

    SHT30_Read_All();

  TM1621C_ShowTH( RHT[0].temp, RHT[0].humi,  3);



}
