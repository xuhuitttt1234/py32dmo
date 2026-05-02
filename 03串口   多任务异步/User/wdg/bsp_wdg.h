#ifndef __BSP_WDG_H
#define __BSP_WDG_H

/* 包含其他头文件 */
#include "py32f0xx_hal.h"



/* 宏定义 */

/* 全局变量声明 */
extern IWDG_HandleTypeDef   IwdgHandle;

/* 函数声明 */
void Bsp_IWDG_Init(void);


#endif /* __BSP_LED_H */

