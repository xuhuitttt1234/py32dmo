#include "led/bsp_led.h"
#include "py32f0xx_hal.h"
#include "py32f0xx_hal_rcc.h"

// LED 设备列表定义（根据硬件配置）
Led_GPIO_t g_gpioList[] =
{
    {GPIOF, GPIO_PIN_3},    /* LED0: RUN (PF3) */
};

// 实际 LED 数量
const uint8_t LED_NUM_MAX = sizeof(g_gpioList) / sizeof(g_gpioList[0]);

/**
 * @brief LED 硬件初始化
 */
void LedDrvInit(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    LED_RCC_CLK_EN;
    __HAL_RCC_GPIOF_CLK_ENABLE();

    // 通用配置
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;    // 推挽输出
    gpio_init.Pull = GPIO_PULLUP;            // 上拉
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;  // 高速

    // 初始化所有 LED
    for (uint8_t i = 0; i < LED_NUM_MAX; i++)
    {
        gpio_init.Pin = g_gpioList[i].pin;   // 引脚编号
        HAL_GPIO_Init(g_gpioList[i].gpio, &gpio_init);
        TurnOffLed(i);                       // 初始关闭
    }
}

/**
 * @brief 点亮指定 LED
 * @param ledNo: LED 编号（使用 LED0/LED1 等宏）
 */
void TurnOnLed(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX)
        return;

    // 高平点亮（根据硬件修改）
    HAL_GPIO_WritePin(g_gpioList[ledNo].gpio, g_gpioList[ledNo].pin, GPIO_PIN_SET);
}

/**
 * @brief 熄灭指定 LED
 * @param ledNo: LED 编号
 */
void TurnOffLed(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX)
        return;

    // 低电平熄灭（根据逻辑对应调整）
    HAL_GPIO_WritePin(g_gpioList[ledNo].gpio, g_gpioList[ledNo].pin, GPIO_PIN_RESET);
}

/**
 * @brief 翻转指定 LED 状态
 * @param ledNo: LED 编号
 */
void ToggleLed(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX)
        return;

    HAL_GPIO_TogglePin(g_gpioList[ledNo].gpio, g_gpioList[ledNo].pin);
}


void led_callback(void)
{
}

/* ================================================================
 * LED 模式管理
 * 节拍周期 50 ms，计数器以 20 ticks（1 s）为一轮回绕。
 *
 * SLOW (1 Hz):   ON 500ms / OFF 500ms  → 每 10 tick 切换
 * FAST (5 Hz):   ON 100ms / OFF 100ms  → 每  2 tick 切换
 * BEAT (心跳):   ON 100ms OFF 100ms ON 100ms OFF 700ms（1 s 周期）
 * ================================================================ */
#define LED_TICK_WRAP   20U   /* LCM(10, 2, 20) */

static led_mode_t s_modes[1]    = { LED_MODE_BEAT };
static uint8_t    s_ticks[1]    = { 0U };

void LED_SetMode(uint8_t ledNo, led_mode_t mode)
{
    if (ledNo >= LED_NUM_MAX) return;
    s_modes[ledNo] = mode;
    s_ticks[ledNo] = 0U;
    switch (mode) {
        case LED_MODE_OFF:  TurnOffLed(ledNo); break;
        case LED_MODE_ON:   TurnOnLed(ledNo);  break;
        default:            TurnOffLed(ledNo); break;  /* 动画从熄灭态起始 */
    }
}

led_mode_t LED_GetMode(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX) return LED_MODE_OFF;
    return s_modes[ledNo];
}

void LED_Tick(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX) return;

    uint8_t t = s_ticks[ledNo];

    switch (s_modes[ledNo]) {
        case LED_MODE_OFF:
            TurnOffLed(ledNo);
            break;
        case LED_MODE_ON:
            TurnOnLed(ledNo);
            break;
        case LED_MODE_SLOW: {
            /* 0-9: ON   10-19: OFF */
            uint8_t phase = t % 20U;
            if (phase < 10U) TurnOnLed(ledNo); else TurnOffLed(ledNo);
            break;
        }
        case LED_MODE_FAST: {
            /* 0-1: ON   2-3: OFF  (period=4 ticks) */
            uint8_t phase = t % 4U;
            if (phase < 2U) TurnOnLed(ledNo); else TurnOffLed(ledNo);
            break;
        }
        case LED_MODE_BEAT: {
            /* 0-1: ON  2-3: OFF  4-5: ON  6-19: OFF */
            uint8_t phase = t % 20U;
            if (phase <= 1U || (phase >= 4U && phase <= 5U))
                TurnOnLed(ledNo);
            else
                TurnOffLed(ledNo);
            break;
        }
        default:
            break;
    }

    if (++s_ticks[ledNo] >= LED_TICK_WRAP)
        s_ticks[ledNo] = 0U;
}
