#include "Sysrun/Sysrun.h"
#include "adc/bsp_adc.h"

void Sys_Init(void)
{
    HAL_Init();
    APP_SystemClockConfig();

    LedDrvInit();
    BSP_KEY_Init();
    BSP_USART_Init();
    Bsp_ADC_SingleConv_Polling_Init();
}
