#ifndef __MIC_OS_H__
#define __MIC_OS_H__

/*
 * mic_os.h — 轻量级协作式操作系统
 *
 * 基于 Protothread 的任务调度 + 软件定时器
 * 纯 C 实现，无硬件依赖，通过 os_port.h 对接底层
 *
 * 文件结构：
 *   os_list.h   — 链表 & 环形缓冲区（纯C）
 *   os_port.h   — 移植层接口（换平台只改此文件和 os_port.c）
 *   mic_os.h    — 本文件，OS 全部 API
 *   mic_os.c    — OS 调度核心实现
 *
 * 典型用法：
 *   os_init();
 *   os_task_create(&my_task, my_task_func, NULL);
 *   while (1) { os_run(); }
 */

#include <stddef.h>
#include <stdint.h>
#include "os_list.h"
#include "os_port.h"

/* ================================================================
 * 返回码
 * ================================================================ */
#define OS_R_OK     0x00    /* 操作成功 */
#define OS_R_TMO    0x01    /* 等待超时 */
#define OS_R_ERR    0x02    /* 操作失败 */

/* ================================================================
 * 同步原语类型
 * ================================================================ */
typedef uint32_t os_semaphore;
typedef uint8_t  os_mutex;

/* ================================================================
 * 软件定时器
 * ================================================================ */
typedef struct {
    void    *next;                      /* 链表指针（必须是第一个字段） */
    uint32_t start;                     /* 本次计时起点（os_port_tick_get 单位） */
    uint32_t interval;                  /* 定时间隔 */
    void   (*f)(void *, void *);        /* 到期回调函数 */
    void    *ptr;                       /* 回调参数 */
    uint8_t  en;                        /* 1=使能 */
    uint8_t  repeat;                    /* 1=循环定时，0=单次 */
    uint8_t  created;                   /* 1=已创建并入链表 */
    uint8_t  reserved;
} os_timer_t;

/* ================================================================
 * 任务控制块
 * ================================================================ */
typedef struct os_task_t {
    void    *next;                      /* 链表指针（必须是第一个字段） */
    uint32_t lc;                        /* Protothread 断点（行号） */
    int    (*f)(void *, void *);        /* 任务函数 */
    void    *ptr;                       /* 任务参数 */
    uint32_t events;                    /* 已发生的事件标志 */
    uint32_t waits;                     /* os_evt_wait_or 命中的标志 */
    uint32_t timestamp;                 /* 等待操作的起始时间 */
    uint8_t  result;                    /* 最近一次等待的结果（OS_R_*） */
    uint8_t  yield_flag;                /* yield 内部状态 */
    uint8_t  created;                   /* 1=已创建并入链表 */
    uint8_t  reserved;
} os_task_t;

/* ================================================================
 * Protothread 状态码
 * ================================================================ */
#define OS_WAITING  0   /* 任务正在等待 */
#define OS_YIELDED  1   /* 任务主动让出 */
#define OS_EXITED   2   /* 任务提前退出（带错误码） */
#define OS_ENDED    3   /* 任务正常结束 */

/* ================================================================
 * Protothread 任务框架宏
 *
 * 用法：
 *   int my_task(void *task, void *ptr) {
 *       os_begin(task);
 *       // ... 任务逻辑 ...
 *       os_delay(task, 1000);
 *       os_end(task);
 *   }
 * ================================================================ */
#define os_task(t)              ((os_task_t *)(t))
#define os_begin(t)             { os_task(t)->yield_flag = 1; switch(os_task(t)->lc) { case 0:
#define os_end(t)               } os_task(t)->yield_flag = 0; os_task(t)->lc = 0; return OS_ENDED; }
#define os_exit(t, err)         do { os_task(t)->lc = 0; os_task(t)->result = (err); return OS_EXITED; } while(0)
#define os_error(t)             (os_task(t)->result)

/* ================================================================
 * 延时（在任务中使用）
 *
 * os_delay(task, timeout)     — 等待 timeout 个 tick
 * os_delay_ms(task, ms)       — 等待 ms 毫秒（无需手动调用 OS_MS_TO_TICK）
 * os_cond_wait_ms(t, c, ms)   — 条件等待，超时单位毫秒
 * ================================================================ */
#define os_delay_ms(t, ms)              os_delay(t, OS_MS_TO_TICK(ms))
#define os_cond_wait_ms(t, cond, ms)    os_cond_wait(t, cond, OS_MS_TO_TICK(ms))

#define os_delay(t, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (os_port_tick_get() - os_task(t)->timestamp < (timeout)) { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 条件等待
 *
 * os_cond_wait(task, cond, timeout)
 *   等待 cond 为真，或超时返回 OS_R_TMO
 * ================================================================ */
#define os_cond_wait(t, cond, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (cond) { \
                os_task(t)->result = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 主动让出（yield）
 *
 * os_task_yield(task)  — 本轮让出 CPU，下轮继续
 * ================================================================ */
#define os_task_yield(t) \
    do { \
        os_task(t)->yield_flag = 0; \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (os_task(t)->yield_flag == 0) { \
                return OS_YIELDED; \
            } \
    } while(0)

/* ================================================================
 * 子任务等待
 *
 * os_task_wait(task, other, timeout)
 *   等待 other 任务执行完毕（返回 >= OS_EXITED）
 * ================================================================ */
#define os_task_wait(t, other, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (os_task(other)->f(os_task(other), os_task(other)->ptr) >= OS_EXITED) { \
                os_task(t)->result = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 事件标志
 *
 * os_evt_set(task, flags)          — 从任意上下文（含中断）发送事件
 * os_evt_clr(task, flags)          — 清除事件标志
 * os_evt_get(task)                 — 获取 os_evt_wait_or 命中的标志
 * os_evt_wait_and(task, flags, to) — 等待所有标志同时置位
 * os_evt_wait_or(task, flags, to)  — 等待任意标志置位
 * ================================================================ */
#define os_evt_set(t, flags) \
    do { \
        OS_ENTER_CRITICAL(); \
        os_task(t)->events |= (flags); \
        OS_EXIT_CRITICAL(); \
    } while(0)
#define os_evt_clr(t, flags)        (os_task(t)->events &= ~(flags))
#define os_evt_get(t)               (os_task(t)->waits)

#define os_evt_wait_and(t, wait_flags, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if ((os_task(t)->events & (wait_flags)) == (wait_flags)) { \
                os_task(t)->events &= ~(wait_flags); \
                os_task(t)->result = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

#define os_evt_wait_or(t, wait_flags, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (os_task(t)->events & (wait_flags)) { \
                os_task(t)->waits   = os_task(t)->events & (wait_flags); \
                os_task(t)->events &= ~(wait_flags); \
                os_task(t)->result  = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 信号量
 *
 * os_sem_init(sem, count)          — 初始化
 * os_sem_send(task, sem)           — 释放（可在中断中调用）
 * os_sem_wait(task, sem, timeout)  — 等待获取
 * ================================================================ */
#define os_sem_init(sem, count)         ((sem) = (count))
#define os_sem_send(t, sem) \
    do { \
        OS_ENTER_CRITICAL(); \
        (sem) += 1; \
        OS_EXIT_CRITICAL(); \
    } while(0)
#define os_sem_wait(t, sem, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if (sem) { \
                (sem) -= 1; \
                os_task(t)->result = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 互斥量
 *
 * os_mut_init(mut)                 — 初始化（解锁状态）
 * os_mut_wait(task, mut, timeout)  — 加锁
 * os_mut_release(task, mut)        — 解锁
 * ================================================================ */
#define os_mut_init(mut)                ((mut) = 0)
#define os_mut_release(t, mut)          ((mut) = 0)
#define os_mut_wait(t, mut, timeout) \
    do { \
        os_task(t)->timestamp = os_port_tick_get(); \
        os_task(t)->lc = __LINE__; \
        case __LINE__: \
            if ((mut) == 0) { \
                (mut) = 1; \
                os_task(t)->result = OS_R_OK; \
            } else if (os_port_tick_get() - os_task(t)->timestamp >= (timeout)) { \
                os_task(t)->result = OS_R_TMO; \
            } else { \
                return OS_WAITING; \
            } \
    } while(0)

/* ================================================================
 * 调试工具
 * ================================================================ */
#ifdef OS_DEBUG
void dumphex(const char *label, const uint8_t *data, uint32_t size);
#else
#define dumphex(label, data, size)  ((void)0)
#endif

/* ================================================================
 * OS 核心 API
 * ================================================================ */

/** 初始化 OS（含硬件移植层），在 main() 最开始调用 */
void os_init(void);

/** OS 主循环，在 while(1) 中持续调用 */
void os_run(void);

/* ---- 定时器 ---- */

/**
 * 创建定时器（静态分配，仅初始化一次）
 * @param timer    定时器控制块（静态或全局变量）
 * @param f        到期回调函数 f(timer, ptr)
 * @param ptr      传给回调的参数
 */
void os_timer_create(os_timer_t *timer, void (*f)(void *, void *), void *ptr);

/**
 * 启动定时器
 * @param interval  定时间隔（tick数）
 * @param repeat    1=循环，0=单次
 * @param immediate 1=立即触发一次，0=等待 interval 后触发
 */
void os_timer_start(os_timer_t *timer, uint32_t interval, uint8_t repeat, uint8_t immediate);

/** 重置定时器起点（不改变间隔和模式） */
void os_timer_reset(os_timer_t *timer);

/** 暂停定时器（不从链表移除，可 start 重新启动） */
void os_timer_stop(os_timer_t *timer);

/** 销毁定时器（从链表移除，需重新 create 才能再用） */
void os_timer_delete(os_timer_t *timer);

/* ---- 任务 ---- */

/**
 * 创建并启动任务
 * @param task  任务控制块（静态或全局变量）
 * @param f     任务函数 f(task, ptr)，返回 OS_WAITING/OS_YIELDED/OS_EXITED/OS_ENDED
 * @param ptr   传给任务函数的参数
 */
void os_task_create(os_task_t *task, int (*f)(void *, void *), void *ptr);

/** 从调度链表中移除任务 */
void os_task_delete(os_task_t *task);

/* ---- 统计（调试用） ---- */

/** 返回当前定时器数量 */
int os_timer_count(void);

/** 返回当前任务数量 */
int os_task_count(void);

#endif /* __MIC_OS_H__ */
