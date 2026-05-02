#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "py32f0xx_hal.h"

// LED 设备结构体定义
typedef struct
{
    GPIO_TypeDef* gpio;    // GPIO 端口
    uint32_t pin;          // 引脚号
} Led_GPIO_t;

// 外部变量：LED 设备列表（在对应 C 文件中定义）
extern Led_GPIO_t g_gpioList[];
extern const uint8_t LED_NUM_MAX;
#define  LED_RCC_CLK_EN   __HAL_RCC_GPIOF_CLK_ENABLE();
#define LED0     0   /* PF3 RUN */
// 可根据实际情况补充定义

// 接口函数
void LedDrvInit(void);
void TurnOnLed(uint8_t ledNo);
void TurnOffLed(uint8_t ledNo);
void ToggleLed(uint8_t ledNo);
void led_callback(void);

#endif /* __BSP_LED_H */
