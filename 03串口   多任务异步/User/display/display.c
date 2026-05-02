#include "py32f0xx_hal.h"
#include "display.h"
#include "key/bsp_key.h" 
#include "Sysrun/Sysrun.h"
volatile Page_t  Page=ReadP;
volatile Page_t  last_Page=ReadP;  //? 新增：上一次页面状态
//volatile uint8_t Key_num = 0;     //? 推荐：按键值也加volatile，防止优化
volatile Key_flag_t Key_flag ;
static void  Display_read(void)
{
    //? 【已删】Page_POW_Read( );  画面渲染函数移到任务里的切换判断中
    //显示    电量    XX%        读
    //如果长按K1进入参数1
    if(Key_num==KEY1_Press)//与写界面一样
    {
        Page=Pram1;
    }
    //如果单击K1进入从读切换到写
    else if(Key_num==KEY1_Click)
    {
        Page=WriteP;
    }
    //如果单击K4发送读地址命令，接收命令后显示   如果读成功   “通讯地址是XX”   失败为原界面
    else if(Key_num==KEY4_Click)
    {
        //你的读地址逻辑写这里
			
			Key_flag.Read=1;
			//RW_RF_Adr(Readf ,0  );
			 
    }
		
		
		
		
		
		
		
		
}

static void  Display_Write(void)
{
    //? 【已删】Page_POW_Write( );  画面渲染函数移到任务里的切换判断中
    //显示    "电量    XX%        写"
    //如果长按K1进入参数1
    if(Key_num==KEY1_Press)//与读界面一样
    {
        Page=Pram1;
    }
    //如果单击K1进入从写切换到读
    else if(Key_num==KEY1_Click)
    {
        Page=ReadP;
    }
    //如果单击K4发送写地址命令，接收命令后显示    如果写成功   “地址写入XX    成功”   失败为原界面
    else if(Key_num==KEY4_Click)
    {
			
		     	Key_flag.Write=1;
       // RW_RF_Adr(Writef ,RF_Addr  );
		 
    }
		
		 else if(Key_num==KEY2_Click)
    {
         RF_Addr++;
			
			       OLED_Clear( ); 
			      Page_POW_Write();
			
    }
     
    else if(Key_num==KEY3_Click)
    {
         
			   RF_Addr--;
			      OLED_Clear( ); 
			      Page_POW_Write();
			
			
		 
			 
    }
		else if(Key_num==KEY2_Press)
    {
         RF_Addr+=10;
			
			       OLED_Clear( ); 
			      Page_POW_Write();
			
    }
     
    else if(Key_num==KEY3_Press)
    {
         
			   RF_Addr-=10;
			      OLED_Clear( ); 
			      Page_POW_Write();
			
			
		 
			 
    }
		
		
		
		
		
		
		
}

static void  Display_Pram1(void)
{
    //? 【已删】Page_Pram(1);  画面渲染函数移到任务里的切换判断中
    //如果单击K1进入参数2
    if(Key_num==KEY1_Click)
    {
        Page=Pram2;
    }
}

static void  Display_Pram2(void)
{
    //? 【已删】Page_Pram(2);  画面渲染函数移到任务里的切换判断中
    //如果单击K1进入参数3
    if(Key_num==KEY1_Click)
    {
        Page=Pram3;
    }
}

static void  Display_Pram3(void)
{
    //? 【已删】Page_Pram(3);  画面渲染函数移到任务里的切换判断中
    //如果单击K1进入读界面
    if(Key_num==KEY1_Click)
    {
        Page=ReadP;
    }
}

void   Display_task(void)
{
	
	
	static  uint8_t   sRF_ADR;	
    Key_num= KEY_Event_Proc( ); 
      
    //? ? ? 核心新增：页面切换判断，只有页面改变时，才执行1次画面渲染函数
    if(Page != last_Page)
    {
			   OLED_Clear( ); 
        switch(Page)
        {
            case	ReadP:   Page_POW_Read();    break;  //读界面，只渲染1次
            case	WriteP:    Page_POW_Write();   break;  //写界面，只渲染1次
            case	Pram1:    Page_Pram(1);       break;  //参数1，只渲染1次
            case	Pram2:    Page_Pram(2);       break;  //参数2，只渲染1次
            case	Pram3:    Page_Pram(3);       break;  //参数3，只渲染1次
            default:      break;
        }
        last_Page = Page; //? 关键：更新上一次页面，保证下次不重复执行
    }
		
		
//		if(sRF_ADR!=RF_Addr)
//	{
//	
//	      OLED_Clear( ); 
//        switch(Page)
//        {
//            case	ReadP:   Page_POW_Read();    break;  //读界面，只渲染1次
//            case	WriteP:    Page_POW_Write();   break;  //写界面，只渲染1次
//             
//            default:      break;
//        }
//	
//	
//	}
//		sRF_ADR =RF_Addr;

    //? 原有逻辑不变：按键事件处理 + 页面跳转
    switch(Page)
    {
        case	ReadP:    Display_read( )     ;  break;
        case	WriteP:   Display_Write( )    ;  break;
        case	Pram1:   Display_Pram1( )    ;  break;
        case	Pram2:   Display_Pram2( )    ;  break;
        case	Pram3:   Display_Pram3( )    ;  break;
        default:      break;
    }					
    Key_num= 0;
		
		
		
		Key_flag_scan( );
		
		
}






void  Key_flag_scan(void)
{

    
	  if(  Key_flag.Read)
		{
		
		  RW_RF_Adr(Readf ,0  );  
//			 UART_Send_Data(send ,  8) ; 
//			 UART_Send_Data(tx_buf ,  8) ; 
			Key_flag.Read=0;
		
		}
			//
	  if(  Key_flag.Write)
			
		{
		
		
         RW_RF_Adr(Writef ,RF_Addr  );
 		Key_flag.Write=0;
//			UART_Send_Data(tx_buf ,  8) ; 
		}

}







