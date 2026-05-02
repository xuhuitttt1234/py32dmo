#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include <stdio.h>
#include <string.h>

/* ---- 配置区（只改这里）---- */
#define UART2_SEND_INTERVAL_MS   1000U

static os_timer_t timer;
static char buf[32];

static void on_timer(void *t, void *ptr)
{
    snprintf(buf, sizeof(buf), "[U2] tick:%u\r\n",
             (unsigned int)os_port_tick_get());
    UART_Send_Data(&uart2, (uint8_t *)buf, (uint16_t)strlen(buf));
}

void task_uart2_init(void)
{
    os_timer_create(&timer, on_timer, NULL);
    os_timer_start(&timer, OS_MS_TO_TICK(UART2_SEND_INTERVAL_MS), 1, 0);
}
