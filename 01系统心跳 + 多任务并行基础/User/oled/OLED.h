#ifndef __OLED_H
#define __OLED_H
#include "Sysrun/Sysrun.h"


typedef struct
{
   
    GPIO_TypeDef* gpio;    // GPIO端口
    uint32_t pin;          // 引脚号
} 	OLED_GPIO_t;
//  @arg GPIO_PIN_RESET: to clear the port pin
//  *            @arg GPIO_PIN_SET: to set the port pin
 

// 外部声明LED设备列表和数量（在C文件中定义）
extern OLED_GPIO_t OLED_gpioList[];
extern const uint8_t OLED__NUM_MAX;
#define  OLED_RCC_CLK_EN   __HAL_RCC_GPIOA_CLK_ENABLE();

// 替换掉你原来的两个宏，完美适配BitAction枚举，彻底无警告
#define OLED_W_SCL(x)    HAL_GPIO_WritePin(OLED_gpioList[0].gpio, OLED_gpioList[0].pin, x ? GPIO_PIN_SET : GPIO_PIN_RESET)
#define OLED_W_SDA(x)    HAL_GPIO_WritePin(OLED_gpioList[1].gpio, OLED_gpioList[1].pin, x ? GPIO_PIN_SET : GPIO_PIN_RESET)


void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowChinese(uint8_t Line, uint8_t Column, uint8_t Index);
//void OLED_Show_12x32_Num(uint8_t x, uint8_t y, uint8_t num_index, uint8_t color);


void Page_POW_Read(void);
void Page_POW_Write(void);
	void Page_Write_Sc(void);
		void Page_Read_Sc(void);
void Page_Pram(uint8_t pram);

void OLED_ShowBigData(uint8_t Line, uint8_t Column, uint32_t num);
void OLED_Show32x32HZ(uint8_t Line, uint8_t Column, uint8_t Index);
void OLED_Show32x32HZ_String(uint8_t Line, uint8_t Column, uint8_t Indexs[], uint8_t len);

// font2432.h  0.91寸OLED专用 24x32 加粗宋体数字 0-9
// 取模规则：纵向取模，字节倒序，阴码，前景色1，背景色0 (和你原始字库一致)
// 尺寸：宽24像素 高32像素  索引：0(0)、1(1)、2(2)、3(3)、4(4)、5(5)、6(6)、7(7)、8(8)、9(9)
 

// 0.91寸OLED 专用 24x32 加粗数字0-9 (严格按你的取模规则：纵向取模 正向字节 3行×16列)
// 索引：0=0,1=1,2=2,3=3,4=4,5=5,6=6,7=7,8=8,9=9  尺寸：宽24 高32  可直接替换你的旧字库
void OLED_ShowString12x32(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowChar12x32(uint8_t Line, uint8_t Column, char Char);


void OLED_ShowBigChar12x32(uint8_t Line, uint8_t Column, uint8_t chr_idx);
	void OLED_ShowBigString12x32(uint8_t Line, uint8_t Column, char *str);

//void OLED_ShowBigStrAuto(uint8_t Line, uint8_t Column, char *str);
//void OLED_ShowBigNumStrAuto(uint8_t Line, uint8_t Column, char *str);
//void OLED_ShowBigAllStrAuto(uint8_t Line, uint8_t Column, char *str);
//void Test_ReverseByte(void);
void OLED_ShowBigCharAuto(uint8_t Line, uint8_t Column, char ch);
void OLED_ShowBigString(uint8_t Line, uint8_t Column, char *str);
 

#endif
