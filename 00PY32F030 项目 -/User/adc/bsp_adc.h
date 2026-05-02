#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "Sysrun/Sysrun.h"

/* 定义目标结构体 */
typedef struct
{
  //uint16_t  c1;    // USB ADC原始值（滤波后）
  uint16_t  c2;    // Power ADC原始值（滤波后）
  //float     v1;    // USB电压值 = c1*3.3*0.6/4095
  float     v2;    // Power电压值 = c2*3.3*0.6/4095
  //uint8_t   Power; // 18650电量百分比（0~100）
}adcv_t;

/* 全局结构体声明：供上层读取最终结果 */
extern adcv_t adc_result;

/* 函数声明 */
void Bsp_ADC_SingleConv_Polling_Init(void);  // ADC初始化
void ADC_UpdateData(void);                   // 采集+滤波+计算（500ms调用）
//void APP_ErrorHandler(void);                  // 错误处理

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line);
#endif /* USE_FULL_ASSERT */

#endif /* __BSP_ADC_H */