#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include <stdio.h>
#include <string.h>

static os_timer_t timer;
static char buf[48];

static void on_timer(void *t, void *ptr)
{
    snprintf(buf, sizeof(buf), "[SYS] uptime: %u s\r\n",
             (unsigned int)(os_port_tick_get() / 1000U));
    UART_Send_Data(&uart1, (uint8_t *)buf, (uint16_t)strlen(buf));
}

void task_print_init(void)
{
//    os_timer_create(&timer, on_timer, NULL);
//    os_timer_start(&timer, OS_MS_TO_TICK(2000), 1, 0);
}
