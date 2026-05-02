#include "mic_os/mic_os.h"
#include "led/bsp_led.h"

/* ---- 配置区（只改这里）---- */
#define HEARTBEAT_LED_ID    LED0
#define HEARTBEAT_TICK_MS   50U     /* 与 LED_Tick 节拍一致 */

static os_timer_t s_tick_tmr;

static void on_tick(void *t, void *ptr)
{
    /* 驱动所有 LED 的动画节拍，包括协议层通过 LED_SetMode 设定的模式 */
    for (uint8_t i = 0U; i < LED_NUM_MAX; i++)
        LED_Tick(i);
}

void task_heartbeat_init(void)
{
    LED_SetMode(HEARTBEAT_LED_ID, LED_MODE_BEAT);   /* 上电默认心跳 */
    os_timer_create(&s_tick_tmr, on_tick, NULL);
    os_timer_start(&s_tick_tmr, OS_MS_TO_TICK(HEARTBEAT_TICK_MS), 1, 0);
}
