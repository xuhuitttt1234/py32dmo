#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "py32f0xx_hal.h"

// LED设备结构体定义
typedef struct
{
   
    GPIO_TypeDef* gpio;    // GPIO端口
    uint32_t pin;          // 引脚号
} Led_GPIO_t;

// 外部声明LED设备列表和数量（在C文件中定义）
extern Led_GPIO_t g_gpioList[];
extern const uint8_t LED_NUM_MAX;
#define  LED_RCC_CLK_EN   __HAL_RCC_GPIOA_CLK_ENABLE();
// LED编号宏定义（增加代码可读性）
#define LED0     0
#define LED1     1
#define LED2     2
// 可根据实际数量继续添加

// 函数声明
void LedDrvInit(void);
void TurnOnLed(uint8_t ledNo);
void TurnOffLed(uint8_t ledNo);
void ToggleLed(uint8_t ledNo);
void led_callback(void);

#endif /* __BSP_LED_H */
