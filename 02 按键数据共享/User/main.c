#include "Sysrun/Sysrun.h"
#include "tasks/task_heartbeat.h"
#include "tasks/task_print.h"
#include "tasks/task_key.h"
#include "tasks/task_uart2.h"
#include "shared_data/shared_data.h"

int main(void)
{
    Sys_Init();
    os_init();

    SharedData_Init();
    task_heartbeat_init();
    task_print_init();
    task_key_init();
    task_uart2_init();

    while (1) {
        os_run();
    }
}
