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

/* ---- LED 模式管理（供协议层控制）---- */
typedef enum {
    LED_MODE_OFF  = 0x00U,   /* 灭       */
    LED_MODE_ON   = 0x01U,   /* 常亮     */
    LED_MODE_SLOW = 0x02U,   /* 慢闪 1Hz */
    LED_MODE_FAST = 0x03U,   /* 快闪 5Hz */
    LED_MODE_BEAT = 0x04U,   /* 心跳     */
} led_mode_t;

void       LED_SetMode(uint8_t ledNo, led_mode_t mode);
led_mode_t LED_GetMode(uint8_t ledNo);

/*
 * LED 动画节拍驱动，每 50 ms 调用一次。
 * task_heartbeat / task_proto 的 led_tick 定时器负责调用。
 */
void LED_Tick(uint8_t ledNo);

#endif /* __BSP_LED_H */
