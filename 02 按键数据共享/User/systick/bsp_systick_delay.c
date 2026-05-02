/**
  ******************************************************************************

  *
  ******************************************************************************
  */
#include "systick/bsp_systick_delay.h"

volatile uint64_t g_sysRunTime = 0;
volatile uint32_t g_system_tick_ms;

/**
***********************************************************
* @brief 注册回调函数（保留回调函数）
* @param pFunc, 注册回调函数地址
* @return
***********************************************************
*/

/* us 延时系数 */
static  uint8_t  fac_us = HSI_VALUE / 1000000;


/**
  * @brief   us 延时函数，1us 为一个单位
  * @param
  *     @arg nTime: Delay_us(1) 可实现的延时为 1 * 1us = 1us
  * @retval  无
  */
void Delay_us ( __IO uint32_t nTime )
{
    uint32_t ticks;
    uint32_t told,tnow,tcnt=0;
    uint32_t reload=SysTick->LOAD;          // LOAD 的值
    ticks=nTime*fac_us;                     // 需要的节拍数
    told=SysTick->VAL;                      // 刚进入时的计数器值
    while(1)
    {
        tnow=SysTick->VAL;
        if(tnow!=told)
        {
            if(tnow<told)tcnt+=told-tnow;   // 注意 SYSTICK 是一个递减的计数器就可以了
            else tcnt+=reload-tnow+told;
            told=tnow;
            if(tcnt>=ticks)break;           // 时间超过/等于要延迟的时间，则退出
        }
    }
}

/**
  * @brief   ms 延时函数，1ms 为一个单位
  * @param
  *     @arg nTime: Delay_ms(1) 可实现的延时为 1 * 1ms = 1ms
  * @retval  无
  */
void Delay_ms ( __IO uint32_t nTime )
{
    Delay_us(nTime*1000);
}

/**
***********************************************************
* @brief systick 初始化
* @param
* @return
***********************************************************
*/
void SystickInit(void)
{
    /* 1ms 产生一次定时中断 */
    if (SysTick_Config(HAL_RCC_GetSysClockFreq()) / 1000)
    {
        while (1);
    }
}

/**
***********************************************************
* @brief 定时中断服务函数，1ms 产生一次中断
* @param
* @return
***********************************************************
*/
void SysTick_Handler(void)
{
    HAL_IncTick();          /* HAL 超时计数，必须调用，否则 HAL_UART_Transmit 等会卡死 */
    g_system_tick_ms++;
}

/**
***********************************************************
* @brief 获取系统运行时间
* @param
* @return 以 1ms 为单位
***********************************************************
*/
uint64_t GetSysRunTime(void)
{
    return g_sysRunTime;
}


uint32_t millis(void)
{
    return g_system_tick_ms;
}


/**
  * @brief  系统时钟配置函数，内部 HSI 倍频，倍频 48M
  * @param  无
  * @retval 无
  */
void APP_SystemClockConfig(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* 振荡器配置 */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;                          /* 开启 HSI */
    RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;                          /* HSI 1 分频 */
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_24MHz;  /* 配置 HSI 时钟 24MHz */
    RCC_OscInitStruct.HSEState = RCC_HSE_OFF;                         /* 关闭 HSE */
    RCC_OscInitStruct.HSEFreq = RCC_HSE_16_32MHz;
    RCC_OscInitStruct.LSIState = RCC_LSI_OFF;                         /* 关闭 LSI */
    RCC_OscInitStruct.LSEState = RCC_LSE_OFF;                         /* 关闭 LSE */
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;                      /* 开启 PLL */
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    /* 振荡器配置 */
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    /* 时钟源配置 */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1; /* 选择配置时钟 HCLK, SYSCLK, PCLK1 */
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK; /* 选择 PLLCLK 为系统时钟 */
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;        /* AHB 时钟 1 分频 */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;         /* APB 时钟 1 分频 */
    /* 配置时钟源 */
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
    {
        APP_ErrorHandler();
    }
}

/**
  * @brief  错误执行函数
  * @param  无
  * @retval 无
  */
void APP_ErrorHandler(void)
{
    /* 无限循环 */
    while (1)
    {
    }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  断言失败时报告源文件名和源代码行号
  * @param  file：源文件名指针
  * @param  line：断言失败的源代码行号
  * @retval 无
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    /* 用户可以根据需要添加自己的打印信息,
       例如: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
    /* 无限循环 */
    while (1)
    {
    }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/

/*********************************************END OF FILE**********************/
