#ifndef __NTC_H__
#define __NTC_H__

 #include "Sysrun/Sysrun.h"
//宏定义

//定义枚举类型

//定义结构体类型
typedef struct
{
	//void (*Get_NTC_Voltage)(void);           //获取温度电压
	uint16_t usADC_Value;                    //ADC采集值
	float fNTC_Voltage;                      //NTC电压
	
	//void (*Get_Temperature_Value)(void);     //获取温度值
	float fTemperature;                      //温度
} NTC_t;

/* extern variables-----------------------------------------------------------*/
extern NTC_t  NTC;
 void Get_Temperature_Value(void) ;
/* extern function prototypes-------------------------------------------------*/

#endif
/********************************************************
  End Of File
********************************************************/
