#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "Sysrun/Sysrun.h"

/* ����Ŀ��ṹ�� */
typedef struct
{
  //uint16_t  c1;    // USB ADCԭʼֵ���˲���
  uint16_t  c2;    // Power ADCԭʼֵ���˲���
  //float     v1;    // USB��ѹֵ = c1*3.3*0.6/4095
  float     v2;    // Power��ѹֵ = c2*3.3*0.6/4095
  //uint8_t   Power; // 18650�����ٷֱȣ�0~100��
}adcv_t;

/* ȫ�ֽṹ�����������ϲ��ȡ���ս�� */
extern adcv_t adc_result;

/* �������� */
void Bsp_ADC_SingleConv_Polling_Init(void);  // ADC��ʼ��
void ADC_UpdateData(void);                   // �ɼ�+�˲�+���㣨500ms���ã�
//void APP_ErrorHandler(void);                  // ������

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line);
#endif /* USE_FULL_ASSERT */

/*
 * Read one ADC channel directly (blocking, for protocol on-demand query).
 * ch: 0 = PA2 (ADC_CHANNEL_2)
 *     1 = PA3 (ADC_CHANNEL_3)
 * Returns 12-bit raw value; returns 0 for invalid ch.
 */
uint16_t ADC_ReadRaw(uint8_t ch);

#endif /* __BSP_ADC_H */