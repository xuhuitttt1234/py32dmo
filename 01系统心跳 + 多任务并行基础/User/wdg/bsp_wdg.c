/**
  ******************************************************************************
  * @file    bsp_wdg.c
  * @author  embedfire
  * @version V1.0
  * @date    2023-xx-xx
  * @brief   
  ******************************************************************************
  * @attention
  *
  * 实验平台：野火 PY32030开发板 
  * 论坛      ：http://www.firebbs.cn
  * 官网      ：https://embedfire.com/
  * 淘宝      ：https://yehuosm.tmall.com/
  *
  ******************************************************************************
  */
#include "wdg/bsp_wdg.h"


IWDG_HandleTypeDef   IwdgHandle;



/**
  * @brief  初始化WDG函数.
  * @param  timevalue：时间
  * @retval int
  */
void Bsp_IWDG_Init(void)
{
    
	IwdgHandle.Instance = IWDG;                     /* 选择IWDG */
    IwdgHandle.Init.Prescaler = IWDG_PRESCALER_32;  /* 配置32分频 */
    IwdgHandle.Init.Reload = (1000);                /* IWDG计数器重装载值为1000，1s */
    /* 初始化IWDG */
    HAL_IWDG_Init(&IwdgHandle);
	
}







