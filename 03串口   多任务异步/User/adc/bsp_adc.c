/**
  ******************************************************************************
  * @file     bsp_adc.c
  * @author   Puya Semiconductor Co./embedfire
  * @version  V1.0
  * @date     2024
  * @brief    PY32F030 ADC�ɼ�+�˲�+��ѹ/��������
  ******************************************************************************
  */
#include "adc/bsp_adc.h"
 
#include <string.h>

/* ˽�б�������ٷ�ʾ����ȫһ�� */
static ADC_HandleTypeDef             AdcHandle;
static ADC_ChannelConfTypeDef        sConfig;

/* �˲����ã�����ƽ�����ڴ�С��10������������˲�Ч������Ӧ�ٶȣ� */
#define FILTER_WINDOW_SIZE  10
/* 18650﮵�ص�ѹ���������أ����ŵ��ֹ3.0V������4.2V */
#define BATTERY_MIN_VOLT    3.0f    // ��͵�ѹ��0%��
#define BATTERY_MAX_VOLT    4.2f    // ��ߵ�ѹ��100%��
/* ��ѹת��ϵ����3.3(�ο���ѹ)*0.6(��ѹ��)/4095(12λADC���ֵ) */
#define VOLT_CONVERT_COEFF  (3.3f/ 4095.0f )

/* �˲����������洢���FILTER_WINDOW_SIZE��ADCԭʼֵ */
static uint16_t c1_filter_buf[FILTER_WINDOW_SIZE] = {0};
static uint16_t c2_filter_buf[FILTER_WINDOW_SIZE] = {0};
static uint8_t  filter_buf_idx = 0;  // �˲�����������

/* ȫ�ֽṹ�壺�洢���ռ����� */
adcv_t adc_result = {0};

/**
  * @brief  ADC��ӦGPIO���ų�ʼ����PA2=CHANNEL2=c1��PA3=CHANNEL3=c2��
  */
static void BSP_ADC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin  = GPIO_PIN_2 | GPIO_PIN_3;  /* PA2=ch0  PA3=ch1 */
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/**
  * @brief  ADCת����������ȫ���̹ٷ���
  * @param  Channel: ADC_CHANNEL_2(c1)/ADC_CHANNEL_3(c2)
  * @retval ADCԭʼֵ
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
  * @brief  ADC���ú�������ȫ���̹ٷ���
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
  * @brief  ����ƽ���˲�����
  * @param  raw_val: �²ɼ���ADCԭʼֵ
  * @param  buf: �˲�������
  * @retval �˲������Чֵ
  */
static uint16_t ADC_SlideAvgFilter(uint16_t raw_val, uint16_t *buf)
{
  uint32_t sum = 0;
  // 1. ��ֵ���뻺������������ɵ�ֵ��
  buf[filter_buf_idx] = raw_val;
  // 2. �����������������������ڴ�С������
  filter_buf_idx = (filter_buf_idx + 1) % FILTER_WINDOW_SIZE;
  // 3. ���㻺��������ֵ��ƽ��ֵ���˲����ģ�
  for (uint8_t i = 0; i < FILTER_WINDOW_SIZE; i++)
  {
    sum += buf[i];
  }
  return (uint16_t)(sum / FILTER_WINDOW_SIZE);
}

///**
//  * @brief  18650��ص����ٷֱȼ���
//  * @param  volt: ���ʵ�ʵ�ѹ��v2��
//  * @retval �����ٷֱȣ�0~100��
//  */
//static uint8_t ADC_CalcBatteryPercent(float volt)
//{
//  uint8_t percent = 0;
//  // 1. �߽紦�������ڽ�ֹ��ѹ=0%����������=100%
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
//    // 2. ���Լ���ٷֱȣ�(��ǰ��ѹ-��͵�ѹ)/(���-���) * 100
//    percent = (uint8_t)(((volt - BATTERY_MIN_VOLT) / (BATTERY_MAX_VOLT - BATTERY_MIN_VOLT)) * 100);
//  }
//  return percent;
//}

/**
  * @brief  ADC���ݸ��º��������ģ��ɼ����˲������㣩
  * @note   500ms����һ�Σ����adcv_t�ṹ��
  */
void ADC_UpdateData(void)
{
  uint16_t c1_raw, c2_raw;
  
  // 1. �ɼ�ԭʼADCֵ��c1=CHANNEL2��c2=CHANNEL3��
 // c1_raw = (uint16_t)APP_ADCConvert(ADC_CHANNEL_2);
  c2_raw = (uint16_t)APP_ADCConvert(ADC_CHANNEL_3);
  
  // 2. ����ƽ���˲���ȥë�̣�
 // adc_result.c1 = ADC_SlideAvgFilter(c1_raw, c1_filter_buf);
  adc_result.c2 = ADC_SlideAvgFilter(c2_raw, c2_filter_buf);
  
  // 3. �����ѹֵ��ԭʼֵ * 3.3 * 0.6 / 4095
  //adc_result.v1 = adc_result.c1 * VOLT_CONVERT_COEFF;
  adc_result.v2 = adc_result.c2 * VOLT_CONVERT_COEFF;
  
  // 4. ����18650��ص����ٷֱ�
  //adc_result.Power = ADC_CalcBatteryPercent(adc_result.v2);
}

/**
  * @brief  ADC��ʼ�����
  */
void Bsp_ADC_SingleConv_Polling_Init(void)
{
    BSP_ADC_GPIO_Init();
    APP_AdcConfig();
    // ��ʼ���˲������������㣩
    memset(c1_filter_buf, 0, sizeof(c1_filter_buf));
    memset(c2_filter_buf, 0, sizeof(c2_filter_buf));
}

/**
  * @brief  �������������ٷ���
  */
//void APP_ErrorHandler(void)
//{
//  while (1)
//  {
//  }
//}

uint16_t ADC_ReadRaw(uint8_t ch)
{
    uint32_t channel;
    if      (ch == 0U) channel = ADC_CHANNEL_2;
    else if (ch == 1U) channel = ADC_CHANNEL_3;
    else               return 0U;
    return (uint16_t)APP_ADCConvert(channel);
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/