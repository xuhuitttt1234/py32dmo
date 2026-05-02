#ifndef __BSP_SYSTICK_DELAY_H
#define __BSP_SYSTICK_DELAY_H


#include "py32f0xx_hal.h"


					

void Delay_us( __IO uint32_t nTime );
void Delay_ms( __IO uint32_t nTime );


/***********************************************************
* @brief systick初始化
* @param
* @return 
***********************************************************
*/
void SystickInit(void);

/**
***********************************************************
* @brief 获取系统运行时间
* @param
* @return 以1ms为单位
***********************************************************
*/
uint64_t GetSysRunTime(void);

/**
***********************************************************
* @brief 注册任务调度回调函数
* @param pFunc, 传入回调函数地址
* @return 
***********************************************************
*/
void TaskScheduleCbReg(void (*pFunc)(void));
void Key_SysTickCbReg(void (*pFunc)(void)) ;
 

void APP_SystemClockConfig(void);
	void APP_ErrorHandler(void);

#endif /* __BSP_SYSTICK_DELAY_H */

