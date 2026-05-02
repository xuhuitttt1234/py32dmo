 #ifndef __SOFT_TIMER_H
#define __SOFT_TIMER_H

#include "py32f0xx_hal.h"

 
#include <stdint.h>
#include <stdbool.h>

/************************* 宏定义配置 *************************/
// 最大支持的定时器数量，可根据项目需求修改(建议 8~16)
#define MAX_TIMERS        10
// 定时器ID无效值
#define INVALID_TIMER_ID  -1

/************************* 函数指针定义 *************************/
// 定时器超时回调函数类型：定时器到期后执行的函数，无参无返回值
typedef void (*timer_callback_t)(void);

/************************* 定时器结构体定义 *************************/
typedef struct
{
    uint32_t            interval_ms;  // 定时时长(单位:ms)
    uint32_t            last_tick_ms; // 上一次的系统时间戳
    timer_callback_t    callback;     // 超时回调函数
    uint8_t             repeat;       // 0-一次性定时器  1-周期性定时器
    uint8_t             active;       // 0-未使能  1-已使能
}timer_t;

/************************* 对外公开函数声明 *************************/
/**
 * @brief  软件定时器初始化函数
 * @note   在main函数初始化阶段调用，初始化定时器池所有成员为默认值
 * @param  无
 * @retval 无
 */
void SoftTimer_Init(void);

/**
 * @brief  创建一个软件定时器
 * @param  interval_ms: 定时时长，单位ms
 * @param  callback: 定时器超时的回调函数地址
 * @param  repeat: 定时器模式 0-单次 1-周期
 * @retval 成功:返回定时器ID(0~MAX_TIMERS-1)  失败:返回INVALID_TIMER_ID(-1)
 */
int8_t SoftTimer_Create( timer_callback_t callback,uint32_t interval_ms, uint8_t repeat);

/**
 * @brief  删除一个软件定时器(停止并释放资源)
 * @param  timer_id: 要删除的定时器ID(由Create函数返回)
 * @retval 无
 */
void SoftTimer_Delete(timer_callback_t callback);
/**
 * @brief  软件定时器核心调度器
 * @note   必须放在 main函数的while(1)主循环中调用，这是定时器的执行核心
 * @param  无
 * @retval 无
 */
void SoftTimer_Scheduler(void);

/**
 * @brief  获取系统当前毫秒级时间戳(必须实现，对接SysTick)
 * @note   基于内核SysTick定时器，1ms自增1，全局时基
 * @param  无
 * @retval 当前系统时间戳(ms)
 */
uint32_t millis(void);

 

#endif /* __BSP_LED_H */
