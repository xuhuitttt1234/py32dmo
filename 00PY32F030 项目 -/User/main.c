/**
  ******************************************************************************
 
  */
#include "main.h"
//#include "led/bsp_led.h"
 #include "key/bsp_key.h"
//#include "usart/bsp_usart.h"
//#include "systick/bsp_systick_delay.h"
#include "Sysrun/Sysrun.h"
#include "soft_time.h" 
/**
  * @brief  应用程序入口函数.
  * @retval int
  */
	uint8_t send[8]={1,2,3,4,5};
int main(void)
{
    /* 初始化所有外设，Flash接口，SysTick */
	
	Sys_Init();
  os_init();
  
    while (1)
    {
			
//       SoftTimer_Scheduler();
//			   
// 
//			UART_Task();
      //ADC_Get( );
		 
    os_run();
//		  KEY_Event_Proc( );
  
			
    
}

}














