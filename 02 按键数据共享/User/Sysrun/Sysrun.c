#include "Sysrun/Sysrun.h"

void Sys_Init(void)
{
    HAL_Init();
    APP_SystemClockConfig();

    LedDrvInit();
    BSP_KEY_Init();
    BSP_USART_Init();
}
