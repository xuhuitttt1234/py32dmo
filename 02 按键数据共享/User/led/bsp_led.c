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
