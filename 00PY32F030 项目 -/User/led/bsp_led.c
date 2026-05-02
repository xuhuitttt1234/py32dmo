#include "led/bsp_led.h"
#include "py32f0xx_hal.h"
#include "py32f0xx_hal_rcc.h"

// LED设备列表定义（具体硬件配置）
Led_GPIO_t g_gpioList[] =
{
    {  GPIOA, GPIO_PIN_2},  // 继电器: PA2
    {  GPIOF, GPIO_PIN_3},  //RUN灯: PA3
  //  {  GPIOA, GPIO_PIN_4}   // LED2: PA4
    // 新增LED只需在此处添加
};

// 计算LED总数
const uint8_t LED_NUM_MAX = sizeof(g_gpioList) / sizeof(g_gpioList[0]);

/**
 * @brief LED硬件初始化
 */
void LedDrvInit(void)
{
    GPIO_InitTypeDef gpio_init = {0};
		LED_RCC_CLK_EN;
		__HAL_RCC_GPIOF_CLK_ENABLE();
    
    // 通用输出配置
    gpio_init.Mode = GPIO_MODE_OUTPUT_PP;    // 推挽输出
    gpio_init.Pull = GPIO_PULLUP;            // 上拉
    gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;  // 高速
    
    // 初始化所有LED
    for (uint8_t i = 0; i < LED_NUM_MAX; i++)
    {
       
        gpio_init.Pin = g_gpioList[i].pin;   // 配置引脚
        HAL_GPIO_Init(g_gpioList[i].gpio, &gpio_init);
        TurnOffLed(i);                       // 初始关闭
    }
}

/**
 * @brief 点亮指定LED
 * @param ledNo: LED编号（使用LED0/LED1等宏）
 */
void TurnOnLed(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX)
        return;
    
    // 低电平点亮（根据硬件修改）
    HAL_GPIO_WritePin(g_gpioList[ledNo].gpio, g_gpioList[ledNo].pin, GPIO_PIN_SET);
}

/**
 * @brief 熄灭指定LED
 * @param ledNo: LED编号
 */
void TurnOffLed(uint8_t ledNo)
{
    if (ledNo >= LED_NUM_MAX)
        return;
    
    // 高电平熄灭（与点亮逻辑对应）
    HAL_GPIO_WritePin(g_gpioList[ledNo].gpio, g_gpioList[ledNo].pin, GPIO_PIN_RESET);
}

/**
 * @brief 翻转指定LED状态
 * @param ledNo: LED编号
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

