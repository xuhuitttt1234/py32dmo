#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "py32f0xx_hal.h"

// 按键基础宏定义 - 行业通用简写
#define KEY_LOW_ACTIVE     0
#define KEY_HIGH_ACTIVE    1
#define KEY_IDLE           0
#define KEY_PRESS          1
#define KEY_NULL           0
#define KEY_SHORT          1
#define KEY_LONG           2

// 时间配置区【唯一可修改，单位ms】
#define KEY_FILTER_TIME    10
#define KEY_LONG_TIME      500
#define KEY_SCAN_PERIOD    5

// 极简按键结构体 - 仅保留必须成员，无冗余


typedef struct
{
    GPIO_TypeDef* gpio_port;
    uint32_t      gpio_pin;
    uint8_t       active_level;
    uint8_t       status;
    uint8_t       event;
    uint8_t       filter_cnt;
    uint16_t      press_cnt;
    uint8_t       long_flag;
}KEY_DEV;

// 按键编号
#define KEY_NUM_1     0
#define KEY_NUM_2     1
#define KEY_NUM_3     2
#define KEY_NUM_4     3
#define KEY_TOTAL     1




#define KEY1_Click     1
#define KEY1_Press     2
#define KEY2_Click     3
#define KEY2_Press     4 
#define KEY3_Click     5
#define KEY3_Press     6
#define KEY4_Click     7
#define KEY4_Press     8 



extern uint8_t Key_num;
// 对外函数声明【仅4个必要函数，行业通用最少接口】
void BSP_KEY_Init(void);
void KEY_Scan_Task(void);
//uint8_t KEY_Get_Event(uint8_t key_idx);
uint8_t  KEY_Event_Proc(void);

#endif