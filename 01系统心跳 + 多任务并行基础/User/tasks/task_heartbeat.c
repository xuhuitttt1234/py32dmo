#include "mic_os/mic_os.h"
#include "led/bsp_led.h"

static os_task_t s_tcb;

static int run(void *task, void *ptr)
{
    os_begin(task);
    while (1) {
        ToggleLed(LED0);
        os_delay_ms(task, 500);
    }
    os_end(task);
}

void task_heartbeat_init(void)
{
    os_task_create(&s_tcb, run, NULL);
}
