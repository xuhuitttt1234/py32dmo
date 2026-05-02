#ifndef __UARTPROC_H
#define __UARTPROC_H

#include "py32f0xx_hal.h"
//#include "py32f0xx_ll_syscfg.h"  // 包含SYSCFG重映射相关定义（关键）

 extern uint8_t tx_buf[16] ;


volatile  extern uint8_t RF_Addr ;

typedef  enum
{
	  Writef=1, 
   Readf=2  
 


}fAdr_t;



typedef struct
{
 
	 uint32_t count;
	 uint32_t V_REG;
	int32_t P_REG;
	int32_t PF_COUNT;
	int32_t C_REG;
	double V1;
	double 	C1;
	double P1;
	double P2;
	double P3;
	double E_con;
}DL_t;

extern DL_t  DL;




typedef struct
{

     uint8_t adr;
     uint16_t temp;	


}DA_t;
extern DA_t  DA;
unsigned short int CRC16(unsigned char *pchMsg, uint16_t wDataLen);
	void RW_RF_Adr(fAdr_t fAd, uint8_t adr);
void DLJC_Recv(uint8_t*data);
void  Send_tx_DLJK(void);		 
void RW_DA_Recv(uint8_t *data);
 
#endif




 
 
