/**
  ******************************************************************************
 
  *
  ******************************************************************************
  */
#include "Sysrun/Sysrun.h"
// #include "main.h"
//#include "led/bsp_led.h"
//#include "key/bsp_key.h"
//#include "usart/bsp_usart.h"
//#include "systick/bsp_systick_delay.h"
//#include "soft_time.h" 
 #include "adc/bsp_adc.h"

void Sys_Init(void)
{

   HAL_Init();
    /* 系统时钟配置 48M */
    APP_SystemClockConfig();

    LedDrvInit( );
    BSP_KEY_Init();
    SystickInit();
	BSP_USART_Init( ); 
  
	//UART_Send_Data(tx_buf, 8);
 
 SoftTimer_Init();      // 软件定时器初始化
	 Bsp_ADC_SingleConv_Polling_Init( );
//	OLED_Init();
//OLED_Clear();
 
  uint8_t hz1[] = {5,4,2,1}; 
 uint8_t hz2[] = {1,2,4,5};
 
 
 for (uint8_t i = 0; i < 10; i++)
  {
    ADC_UpdateData( );
  }
	
	
	// TM1621C初始化
//    TM1621C_Init();
    
    // 延时1ms
    //TM1621C_DelayMs(1);
    //IIC_delay_ms(2);
    // 清屏
//    TM1621C_ClearScreen();
 
  
 //Page_POW_Read( );
	 SHT30_All_Init( );
 
// SoftTimer_Create(  led_callback, 500,     1);  // 500ms 周期性 LED闪烁
 SoftTimer_Create(  KEY_Scan_Task, 5,     1);  // 500ms 周期性 LED闪烁
  SoftTimer_Create(   ADC_UpdateData, 500,     1);  // 500ms 周期性 LED闪烁
 	SoftTimer_Create(  Get_Temperature_Value , 1000,     1);  // 500ms 周期性 LED闪烁
	SoftTimer_Create(  Send_tx_DLJK , 500,     1);

     //TM1621C_Show_TH_V
}
 
 
/**
***********************************************************
* @brief 在定时器中断服务函数中被间接调用，设置时间片标记，
         需要定时器1ms产生1次中断
* @param
* @return 
***********************************************************
*/
 
 