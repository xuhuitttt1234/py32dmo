#ifndef __SYSRUN_H
#define __SYSRUN_H

#include "py32f0xx_hal.h"
#include <stdio.h>
#include <string.h>

#include "main.h"
#include "led/bsp_led.h"
#include "key/bsp_key.h"
#include "usart/bsp_usart.h"
#include "systick/bsp_systick_delay.h"   /* APP_SystemClockConfig */
#include "mic_os/mic_os.h"

void Sys_Init(void);

#endif /* __SYSRUN_H */
