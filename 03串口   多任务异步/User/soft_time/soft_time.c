#include "led/bsp_led.h"
#include "soft_time.h"
#include "py32f0xx_hal.h"
#include "py32f0xx_hal_rcc.h"

 
 

/************************* 静态全局变量 *************************/
// 定时器池，存放所有创建的软件定时器，私有变量不对外暴露
//static timer_t timer_pool[MAX_TIMERS];
  timer_t timer_pool[MAX_TIMERS];
/**
 * @brief  软件定时器初始化函数
 * @note   初始化所有定时器成员为默认无效状态
 * @param  无
 * @retval 无
 */
void SoftTimer_Init(void)
{
    uint8_t i = 0;
    // 遍历定时器池，初始化所有定时器参数
    for(i = 0; i < MAX_TIMERS; i++)
    {
        timer_pool[i].interval_ms = 0;
        timer_pool[i].last_tick_ms = 0;
        timer_pool[i].callback    = NULL;
        timer_pool[i].repeat      = 0;
        timer_pool[i].active      = 0;
    }
}

/**
 * @brief  创建一个软件定时器
 * @param  interval_ms: 定时时长，单位ms
 * @param  callback: 定时器超时的回调函数地址
 * @param  repeat: 定时器模式 0-单次 1-周期
 * @retval 成功:返回定时器ID(0~MAX_TIMERS-1)  失败:返回INVALID_TIMER_ID(-1)
 */
int8_t SoftTimer_Create(timer_callback_t callback,uint32_t interval_ms,  uint8_t repeat)
{
    uint8_t i = 0;
    // 参数合法性校验
    if( (interval_ms == 0) || (callback == NULL) )
    {
        return INVALID_TIMER_ID;
    }
    
    // 遍历定时器池，寻找空闲的定时器资源
    for(i = 0; i < MAX_TIMERS; i++)
    {
        if(timer_pool[i].active == 0)
        {
            // 填充定时器参数
            timer_pool[i].interval_ms = interval_ms;
            timer_pool[i].last_tick_ms = millis();  // 记录当前时间戳，开始计时
            timer_pool[i].callback    = callback;
            timer_pool[i].repeat      = repeat;
            timer_pool[i].active      = 1;          // 使能定时器
            return i;                               // 返回定时器ID，供外部操作
        }
    }
    return INVALID_TIMER_ID;  // 无空闲定时器，创建失败
}


/**
 * @brief  【重点修改】传入回调函数，删除对应的定时器任务 (你要的核心功能)
 * @note   传入哪个回调，就删除绑定了该回调的定时器，完美匹配你的调用习惯
 * @param  callback: 要删除的定时器对应的回调函数指针
 * @retval 无
 */
void SoftTimer_Delete(timer_callback_t callback)
{
    uint8_t i = 0;
    // 1. 校验：传入的回调函数不能为空
    if(callback == NULL)
    {
        return;
    }
    // 2. 遍历整个定时器池，匹配【激活状态+回调函数一致】的定时器
    for(i = 0; i < MAX_TIMERS; i++)
    {
        // 找到：正在运行的、且绑定了该回调函数的定时器
        if( (timer_pool[i].active == 1) && (timer_pool[i].callback == callback) )
        {
            // 彻底复位定时器所有参数，完全删除任务，恢复空闲状态
            timer_pool[i].interval_ms = 0;
            timer_pool[i].last_tick_ms = 0;
            timer_pool[i].callback    = NULL;
            timer_pool[i].repeat      = 0;
            timer_pool[i].active      = 0;
            // 如果一个回调只绑定一个定时器，匹配到后可以直接break，节省遍历时间
            break;
        }
    }
}


 

/**
 * @brief  软件定时器核心调度器
 * @note   放在main的while(1)中调用，核心逻辑：遍历定时器池，检查是否超时，执行回调
 *         ? 自动处理uint32_t溢出问题，基于无符号数减法特性，永不失效
 *         ? 非阻塞设计，单次执行耗时极短
 * @param  无
 * @retval 无
 */
void SoftTimer_Scheduler(void)
{
    uint8_t i = 0;
    uint32_t now_tick = millis();  // 获取当前系统时间戳
    
    // 遍历所有定时器，逐个检查状态
    for(i = 0; i < MAX_TIMERS; i++)
    {
        // 只处理 已使能 的定时器
        if(timer_pool[i].active == 1)
        {
            // ? 工业级标准写法：无符号数减法，完美处理时间溢出，无需额外判断
            if( (now_tick - timer_pool[i].last_tick_ms) >= timer_pool[i].interval_ms )
            {
                // 定时器超时，执行绑定的回调函数
                if(timer_pool[i].callback != NULL)
                {
                    timer_pool[i].callback();
                }
                
                // 判断定时器模式：周期性/一次性
                if(timer_pool[i].repeat == 1)
                {
                    // 周期性定时器：更新时间戳，重新开始计时
                    timer_pool[i].last_tick_ms = now_tick;
                }
                else
                {
                    // 一次性定时器：执行完成后，失能定时器，释放资源
                    timer_pool[i].active = 0;
                }
            }
        }
    }
}