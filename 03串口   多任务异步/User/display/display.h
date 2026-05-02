#ifndef __DISPLAY_H
#define __DISPLAY_H

//#include "py32f0xx_hal.h"
#include "Sysrun/Sysrun.h"
typedef enum
{
   
	ReadP,
	WriteP,
  Pram1,
	 Pram2,
	 Pram3,


}Page_t;

typedef struct
{
  uint8_t Read:1;
	uint8_t Write:1;

}Key_flag_t;





volatile extern  Key_flag_t Key_flag ;

volatile extern Page_t  Page;

void   Display_task(void);

void  Key_flag_scan(void);


#endif /* __BSP_LED_H */
