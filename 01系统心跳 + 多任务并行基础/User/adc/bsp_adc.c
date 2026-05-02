/**
  ******************************************************************************
  * @file     bsp_adc.c
  * @author   Puya Semiconductor Co./embedfire
  * @version  V1.0
  * @date     2024
  * @brief    PY32F030 ADC采集+滤波+电压/电量计算
  ******************************************************************************
  */
#include "adc/bsp_adc.h"
 
#include <string.h>

/* 私有变量：与官方示例完全一致 */
static ADC_HandleTypeDef             AdcHandle;
static ADC_ChannelConfTypeDef        sConfig;

/* 滤波配置：滑动平均窗口大小（10个样本，兼顾滤波效果和响应速度） */
#define FILTER_WINDOW_SIZE  10
/* 18650锂电池电压参数（空载）：放电截止3.0V，满电4.2V */
#define BATTERY_MIN_VOLT    3.0f    // 最低电压（0%）
#define BATTERY_MAX_VOLT    4.2f    // 最高电压（100%）
/* 电压转换系数：3.3(参考电压)*0.6(分压比)/4095(12位ADC最大值) */
#define VOLT_CONVERT_COEFF  (3.3f/ 4095.0f )

/* 滤波缓冲区：存储最近FILTER_WINDOW_SIZE个ADC原始值 */
static uint16_t c1_filter_buf[FILTER_WINDOW_SIZE] = {0};
static uint16_t c2_filter_buf[FILTER_WINDOW_SIZE] = {0};
static uint8_t  filter_buf_idx = 0;  // 滤波缓冲区索引

/* 全局结构体：存储最终计算结果 */
adcv_t adc_result = {0};

/**
  * @brief  ADC对应GPIO引脚初始化（PA2=CHANNEL2=c1，PA3=CHANNEL3=c2）
  */
static void BSP_ADC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    //GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
		 GPIO_InitStruct.Pin =   GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/**
  * @brief  ADC转换函数（完全复刻官方）
  * @param  Channel: ADC_CHANNEL_2(c1)/ADC_CHANNEL_3(c2)
  * @retval ADC原始值
  */
static uint32_t APP_ADCConvert(uint32_t Channel)
{
  uint16_t adcvalue;
  WRITE_REG(ADC1->CHSELR,0);
  sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;                             
  sConfig.Channel      = Channel;                                      
  if (HAL_ADC_ConfigChannel(&AdcHandle, &sConfig) != HAL_OK)                      
  {
    APP_ErrorHandler();
  }
  HAL_ADC_Start(&AdcHandle);  
  HAL_ADC_PollForConversion(&AdcHandle, 1000000);        
  adcvalue = HAL_ADC_GetValue(&AdcHandle);     
  WRITE_REG(ADC1->CHSELR,0);
  return (uint32_t)adcvalue;
}

/**
  * @brief  ADC配置函数（完全复刻官方）
  */
static void APP_AdcConfig(void)
{
  __HAL_RCC_ADC_FORCE_RESET();
  __HAL_RCC_ADC_RELEASE_RESET();                                         
  __HAL_RCC_ADC_CLK_ENABLE();                                            
  AdcHandle.Instance = ADC1;
  if (HAL_ADCEx_Calibration_Start(&AdcHandle) != HAL_OK)                 
  {
    APP_ErrorHandler();
  }
  AdcHandle.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;              
  AdcHandle.Init.Resolution = ADC_RESOLUTION_12B;                        
  AdcHandle.Init.DataAlign = ADC_DATAALIGN_RIGHT;                        
  AdcHandle.Init.ScanConvMode = ADC_SCAN_DIRECTION_FORWARD;              
  AdcHandle.Init.EOCSelection = ADC_EOC_SINGLE_CONV;                     
  AdcHandle.Init.LowPowerAutoWait = ENABLE;                              
  AdcHandle.Init.ContinuousConvMode = DISABLE;                           
  AdcHandle.Init.DiscontinuousConvMode = DISABLE;                        
  AdcHandle.Init.ExternalTrigConv = ADC_SOFTWARE_START;                  
  AdcHandle.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;   
  AdcHandle.Init.DMAContinuousRequests = DISABLE;                        
  AdcHandle.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;                     
  AdcHandle.Init.SamplingTimeCommon = ADC_SAMPLETIME_41CYCLES_5;         

  if (HAL_ADC_Init(&AdcHandle) != HAL_OK)                                
  {
    //APP_ErrorHandler();
  }
}

/**
  * @brief  滑动平均滤波函数
  * @param  raw_val: 新采集的ADC原始值
  * @param  buf: 滤波缓冲区
  * @retval 滤波后的有效值
  */
static uint16_t ADC_SlideAvgFilter(uint16_t raw_val, uint16_t *buf)
{
  uint32_t sum = 0;
  // 1. 新值存入缓冲区（覆盖最旧的值）
  buf[filter_buf_idx] = raw_val;
  // 2. 缓冲区索引自增，超出窗口大小则重置
  filter_buf_idx = (filter_buf_idx + 1) % FILTER_WINDOW_SIZE;
  // 3. 计算缓冲区所有值的平均值（滤波核心）
  for (uint8_t i = 0; i < FILTER_WINDOW_SIZE; i++)
  {
    sum += buf[i];
  }
  return (uint16_t)(sum / FILTER_WINDOW_SIZE);
}

///**
//  * @brief  18650电池电量百分比计算
//  * @param  volt: 电池实际电压（v2）
//  * @retval 电量百分比（0~100）
//  */
//static uint8_t ADC_CalcBatteryPercent(float volt)
//{
//  uint8_t percent = 0;
//  // 1. 边界处理：低于截止电压=0%，高于满电=100%
//  if (volt <= BATTERY_MIN_VOLT)
//  {
//    percent = 0;
//  }
//  else if (volt >= BATTERY_MAX_VOLT)
//  {
//    percent = 100;
//  }
//  else
//  {
//    // 2. 线性计算百分比：(当前电压-最低电压)/(最高-最低) * 100
//    percent = (uint8_t)(((volt - BATTERY_MIN_VOLT) / (BATTERY_MAX_VOLT - BATTERY_MIN_VOLT)) * 100);
//  }
//  return percent;
//}

/**
  * @brief  ADC数据更新函数（核心：采集→滤波→计算）
  * @note   500ms调用一次，填充adcv_t结构体
  */
void ADC_UpdateData(void)
{
  uint16_t c1_raw, c2_raw;
  
  // 1. 采集原始ADC值（c1=CHANNEL2，c2=CHANNEL3）
 // c1_raw = (uint16_t)APP_ADCConvert(ADC_CHANNEL_2);
  c2_raw = (uint16_t)APP_ADCConvert(ADC_CHANNEL_3);
  
  // 2. 滑动平均滤波（去毛刺）
 // adc_result.c1 = ADC_SlideAvgFilter(c1_raw, c1_filter_buf);
  adc_result.c2 = ADC_SlideAvgFilter(c2_raw, c2_filter_buf);
  
  // 3. 计算电压值：原始值 * 3.3 * 0.6 / 4095
  //adc_result.v1 = adc_result.c1 * VOLT_CONVERT_COEFF;
  adc_result.v2 = adc_result.c2 * VOLT_CONVERT_COEFF;
  
  // 4. 计算18650电池电量百分比
  //adc_result.Power = ADC_CalcBatteryPercent(adc_result.v2);
}

/**
  * @brief  ADC初始化入口
  */
void Bsp_ADC_SingleConv_Polling_Init(void)
{
    BSP_ADC_GPIO_Init();
    APP_AdcConfig();
    // 初始化滤波缓冲区（清零）
    memset(c1_filter_buf, 0, sizeof(c1_filter_buf));
    memset(c2_filter_buf, 0, sizeof(c2_filter_buf));
}

/**
  * @brief  错误处理函数（官方）
  */
//void APP_ErrorHandler(void)
//{
//  while (1)
//  {
//  }
//}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/