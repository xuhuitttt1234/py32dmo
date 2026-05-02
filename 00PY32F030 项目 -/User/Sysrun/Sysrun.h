#ifndef __SYSRUN_H
#define __SYSRUN_H


#include "py32f0xx_hal.h"
#include "OLED_Font.h"
#include "OLED.h"
#include "string.h"
#include "stdio.h"
#include "uart_Proc.h"
#include "display.h"
#include "adc/bsp_adc.h"
#include "NTC.h"

 #include "main.h"
#include "led/bsp_led.h"
#include "key/bsp_key.h"
#include "usart/bsp_usart.h"
#include "systick/bsp_systick_delay.h"
#include "soft_time.h" 
//#include "tm1621c.h"
#include "sht30.h"
#include "mic_os.h" 

typedef struct
{
	uint8_t run;                // 调度标志，1：调度，0：挂起
	uint16_t timCount;          // 时间片计数值
	uint16_t timRload;          // 时间片重载值
	void (*pTaskFuncCb)(void);  // 函数指针变量，用来保存业务功能模块函数地址
} TaskComps_t;

 
void Sys_Init(void);
void TaskHandler(void);					
static void TaskScheduleCb(void);
  
#endif /* __BSP_SYSTICK_DELAY_H */

