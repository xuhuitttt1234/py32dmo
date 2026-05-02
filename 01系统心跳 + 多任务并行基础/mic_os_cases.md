# mic_os 典型案例设计手册

> 硬件平台：PY32F030 · 48MHz  
> 操作系统：mic_os（Protothread + 软件定时器）

---

## 硬件资源速查

| 功能 | 信号 | 引脚 |
|------|------|------|
| 按键 | KEY1~KEY4 | PA15 / PB3 / PB4 / PB5 |
| 指示灯 | RUN | PF3 |
| 串口1 TX/RX | USART1 | PF1 / PF0（19200） |
| 串口2 TX/RX | USART2 | PA0 / PA1（9600） |
| ADC | CH2 / CH3 | PA2 / PA3 |

---

## mic_os API 速查

```c
/* 软件定时器（推荐用于周期性无阻塞动作） */
os_timer_create(&tmr, cb, ptr);
os_timer_start(&tmr, OS_MS_TO_TICK(ms), repeat, immediate);
os_timer_stop(&tmr);

/* Protothread 任务（推荐用于多步骤序列） */
os_task_create(&tcb, func, ptr);
os_delay_ms(task, ms);               // 等待 ms 毫秒
os_cond_wait_ms(task, cond, ms);     // 等待条件成立，最长 ms ms

/* 事件标志（跨任务/中断通知） */
os_evt_set(task, flags);             // 可在中断中调用
os_evt_wait_or(task, flags, timeout);
os_evt_wait_and(task, flags, timeout);

/* 信号量（生产者-消费者） */
os_sem_init(sem, 0);
os_sem_send(task, sem);              // 可在中断中调用
os_sem_wait(task, sem, timeout);

/* 互斥量（共享资源保护） */
os_mut_init(mut);
os_mut_wait(task, mut, timeout);
os_mut_release(task, mut);
```

---

## 案例一：ADC 双通道周期采样 + 均值滤波

**展示特性**：软件定时器 · 多通道ADC · 滑动均值滤波

**场景**：PA2/PA3 每 100ms 采样一次，4 次均值后通过 USART2 输出。

```c
/* task_adc.c */
#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include <stdio.h>
#include <string.h>

#define ADC_SAMPLE_MS   100U
#define ADC_FILTER_N    4U

static os_timer_t s_timer;
static uint16_t   s_buf_ch2[ADC_FILTER_N];
static uint16_t   s_buf_ch3[ADC_FILTER_N];
static uint8_t    s_idx = 0;
static char       s_str[48];

/* 读取 ADC（伪代码，替换为实际 HAL_ADC_GetValue） */
static uint16_t adc_read(uint32_t channel) {
    // HAL_ADC_Start / HAL_ADC_PollForConversion / HAL_ADC_GetValue
    return 0;
}

static uint16_t average(uint16_t *buf) {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_FILTER_N; i++) sum += buf[i];
    return (uint16_t)(sum / ADC_FILTER_N);
}

static void on_timer(void *t, void *ptr) {
    s_buf_ch2[s_idx] = adc_read(ADC_CHANNEL_2);
    s_buf_ch3[s_idx] = adc_read(ADC_CHANNEL_3);
    s_idx = (s_idx + 1) % ADC_FILTER_N;

    if (s_idx == 0) {   /* 每 4 次输出一次均值 */
        snprintf(s_str, sizeof(s_str), "[ADC] CH2=%u CH3=%u\r\n",
                 average(s_buf_ch2), average(s_buf_ch3));
        UART_Send_Data(&uart2, (uint8_t *)s_str, (uint16_t)strlen(s_str));
    }
}

void task_adc_init(void) {
    os_timer_create(&s_timer, on_timer, NULL);
    os_timer_start(&s_timer, OS_MS_TO_TICK(ADC_SAMPLE_MS), 1, 0);
}
```

**优势**：定时器回调极短，不阻塞其他任务；滤波数组滚动更新，无额外开销。

---

## 案例二：ADC 超阈值报警（事件标志跨任务通知）

**展示特性**：`os_evt_set` · `os_evt_wait_or` · 任务间解耦通信

**场景**：ADC 采样定时器检测到超阈值时，设置事件标志；报警任务等待标志，触发 LED 闪烁 + 串口报警。两个任务完全独立，互不调用。

```c
/* task_adc_alert.c */
#include "mic_os/mic_os.h"
#include "led/bsp_led.h"
#include "usart/bsp_usart.h"

#define ADC_THRESHOLD   3000U           /* 报警阈值（12bit ADC） */
#define EVT_ADC_OVER    (1U << 0)       /* 超阈值事件标志 */
#define EVT_ADC_BACK    (1U << 1)       /* 恢复正常事件标志 */

static os_timer_t s_sample_timer;
static os_task_t  s_alert_task;
static uint8_t    s_over = 0;

/* ---- 采样定时器：检测并发送事件 ---- */
static void on_sample(void *t, void *ptr) {
    uint16_t val = adc_read(ADC_CHANNEL_2);
    if (val > ADC_THRESHOLD && !s_over) {
        s_over = 1;
        os_evt_set(&s_alert_task, EVT_ADC_OVER);
    } else if (val <= ADC_THRESHOLD && s_over) {
        s_over = 0;
        os_evt_set(&s_alert_task, EVT_ADC_BACK);
    }
}

/* ---- 报警任务：等待事件，执行动作 ---- */
static int alert_run(void *task, void *ptr) {
    os_begin(task);
    while (1) {
        /* 等待任意报警相关事件，无限超时 */
        os_evt_wait_or(task, EVT_ADC_OVER | EVT_ADC_BACK, OS_MS_TO_TICK(60000));

        if (os_evt_get(task) & EVT_ADC_OVER) {
            UART_Send_Data(&uart1, (uint8_t *)"[ALT] ADC over threshold!\r\n", 27);
            ToggleLed(LED0);
        }
        if (os_evt_get(task) & EVT_ADC_BACK) {
            UART_Send_Data(&uart1, (uint8_t *)"[ALT] ADC normal\r\n", 18);
        }
    }
    os_end(task);
}

void task_adc_alert_init(void) {
    os_task_create(&s_alert_task, alert_run, NULL);
    os_timer_create(&s_sample_timer, on_sample, NULL);
    os_timer_start(&s_sample_timer, OS_MS_TO_TICK(50), 1, 0);
}
```

**优势**：采样逻辑与报警逻辑零耦合；`os_evt_set` 可在任何上下文（含中断）安全调用。

---

## 案例三：按键动态调节 ADC 采样率

**展示特性**：事件驱动 + 动态修改定时器 · 运行时重配

**场景**：KEY1 短按切换采样速率（100ms → 500ms → 1000ms 循环）；KEY2 短按暂停/恢复采样；当前速率通过串口上报。

```c
/* 在 task_key.c 的 on_key1_short / on_key2_short 中调用 */

/* task_adc.c 对外暴露控制接口 */
static const uint32_t s_rates[] = {100U, 500U, 1000U};
static uint8_t  s_rate_idx = 0;
static uint8_t  s_paused   = 0;

void adc_set_next_rate(void) {
    s_rate_idx = (s_rate_idx + 1) % 3;
    os_timer_start(&s_timer, OS_MS_TO_TICK(s_rates[s_rate_idx]), 1, 0);

    char buf[32];
    snprintf(buf, sizeof(buf), "[ADC] rate=%ums\r\n", s_rates[s_rate_idx]);
    UART_Send_Data(&uart1, (uint8_t *)buf, (uint16_t)strlen(buf));
}

void adc_toggle_pause(void) {
    s_paused = !s_paused;
    if (s_paused) os_timer_stop(&s_timer);
    else          os_timer_start(&s_timer, OS_MS_TO_TICK(s_rates[s_rate_idx]), 1, 0);

    UART_Send_Data(&uart1,
        s_paused ? (uint8_t *)"[ADC] paused\r\n"
                 : (uint8_t *)"[ADC] resumed\r\n", 15);
}

/* task_key.c 中 */
static void on_key1_short(void) { adc_set_next_rate(); }
static void on_key2_short(void) { adc_toggle_pause();  }
```

**优势**：`os_timer_start` 可随时重配间隔；运行时调参无需重启，任务状态完整保留。

---

## 案例四：多步骤传感器读取序列（Protothread）

**展示特性**：`os_delay_ms` · 非阻塞多步骤时序 · 优于状态机的可读性

**场景**：模拟 I2C 传感器：① 发送采集命令 → ② 等待 20ms 转换 → ③ 读取结果 → ④ 等待 980ms → 循环。整个过程不阻塞其他任务。

```c
/* task_sensor.c */
#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include <stdio.h>
#include <string.h>

static os_task_t s_tcb;
static char      s_buf[40];

/* 模拟 I2C 操作（替换为实际驱动） */
static void sensor_start_convert(void) { /* write register 0x01 */ }
static uint16_t sensor_read_result(void) { return 1234; }  /* read register 0x02 */

static int sensor_run(void *task, void *ptr) {
    static uint16_t result;
    os_begin(task);
    while (1) {
        /* 步骤1：发送采集命令 */
        sensor_start_convert();

        /* 步骤2：非阻塞等待 20ms 转换完成（其他任务照常运行） */
        os_delay_ms(task, 20);

        /* 步骤3：读取结果并上报 */
        result = sensor_read_result();
        snprintf(s_buf, sizeof(s_buf), "[SNS] val=%u\r\n", result);
        UART_Send_Data(&uart1, (uint8_t *)s_buf, (uint16_t)strlen(s_buf));

        /* 步骤4：等待下次采集周期 */
        os_delay_ms(task, 980);
    }
    os_end(task);
}

void task_sensor_init(void) {
    os_task_create(&s_tcb, sensor_run, NULL);
}
```

**优势**：代码顺序与时序完全一致，无需手写状态机枚举；`os_delay_ms` 期间 CPU 执行其他任务，零忙等。

---

## 案例五：信号量实现 ADC → 处理 → 发送 数据管道

**展示特性**：`os_sem_wait` · `os_sem_send` · 生产者-消费者解耦

**场景**：采样任务每 200ms 采集一次，存入共享缓冲区后释放信号量；处理任务等待信号量，处理后再释放第二个信号量；发送任务最终打包发送。三个任务各司其职，数据顺序流动。

```c
/* task_pipeline.c */
#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include <stdio.h>
#include <string.h>

static os_task_t    s_sample_task;
static os_task_t    s_proc_task;
static os_task_t    s_send_task;
static os_semaphore s_sem_raw;    /* 采样完成信号 */
static os_semaphore s_sem_ready;  /* 处理完成信号 */

static uint16_t s_raw;
static uint32_t s_result;

/* ---- 采样任务 ---- */
static int sample_run(void *task, void *ptr) {
    os_begin(task);
    os_sem_init(s_sem_raw, 0);
    os_sem_init(s_sem_ready, 0);
    while (1) {
        os_delay_ms(task, 200);
        s_raw = adc_read(ADC_CHANNEL_2);
        os_sem_send(task, s_sem_raw);   /* 通知处理任务 */
    }
    os_end(task);
}

/* ---- 处理任务：等待原始数据，做运算 ---- */
static int proc_run(void *task, void *ptr) {
    os_begin(task);
    while (1) {
        os_sem_wait(task, s_sem_raw, OS_MS_TO_TICK(1000));
        /* 模拟滤波/校准计算 */
        s_result = (uint32_t)s_raw * 3300 / 4096;  /* 转换为 mV */
        os_sem_send(task, s_sem_ready); /* 通知发送任务 */
    }
    os_end(task);
}

/* ---- 发送任务：等待处理结果，打包上报 ---- */
static char s_buf[40];
static int send_run(void *task, void *ptr) {
    os_begin(task);
    while (1) {
        os_sem_wait(task, s_sem_ready, OS_MS_TO_TICK(1000));
        snprintf(s_buf, sizeof(s_buf), "[PIPE] %u mV\r\n", (unsigned)s_result);
        UART_Send_Data(&uart2, (uint8_t *)s_buf, (uint16_t)strlen(s_buf));
    }
    os_end(task);
}

void task_pipeline_init(void) {
    os_task_create(&s_sample_task, sample_run, NULL);
    os_task_create(&s_proc_task,   proc_run,   NULL);
    os_task_create(&s_send_task,   send_run,   NULL);
}
```

**优势**：三级流水线，各环节速率可独立调整；信号量保证数据不丢失、不重复处理。

---

## 案例六：互斥量保护串口（多任务共享 UART1）

**展示特性**：`os_mut_wait` · `os_mut_release` · 防止数据交错

**场景**：uptime 打印、ADC 结果、按键事件三路任务共用 UART1，加互斥量防止数据帧交错。

```c
/* uart_mutex.h */
#ifndef __UART_MUTEX_H
#define __UART_MUTEX_H
#include "mic_os/mic_os.h"
extern os_mutex g_uart1_mut;
#define UART1_LOCK(task)    os_mut_wait(task, g_uart1_mut, OS_MS_TO_TICK(100))
#define UART1_UNLOCK(task)  os_mut_release(task, g_uart1_mut)
#endif

/* 在任意任务中使用 */
static int my_task_run(void *task, void *ptr) {
    os_begin(task);
    while (1) {
        os_delay_ms(task, 2000);

        UART1_LOCK(task);           /* 加锁，等待其他任务释放 */
        /* 临界区：独占 UART1 */
        UART_Send_Data(&uart1, (uint8_t *)"[SYS] safe print\r\n", 18);
        UART1_UNLOCK(task);         /* 释放，允许其他任务使用 */
    }
    os_end(task);
}
```

**优势**：只在实际发送时持锁，其他时间完全并发；超时机制防止死锁。

---

## 案例七：任务健康监控（软件看门狗）

**展示特性**：`os_evt_wait_and` · 多任务心跳检测 · 系统级故障诊断

**场景**：每个关键任务定期向监控任务发送"心跳"事件；监控任务等待所有心跳，若某任务超时未上报，则串口告警并可触发系统复位。

```c
/* task_watchdog.c */
#include "mic_os/mic_os.h"
#include "usart/bsp_usart.h"
#include "mic_os/os_port.h"

#define EVT_HB_PRINT    (1U << 0)   /* task_print 心跳 */
#define EVT_HB_ADC      (1U << 1)   /* task_adc 心跳   */
#define EVT_HB_ALL      (EVT_HB_PRINT | EVT_HB_ADC)
#define WATCHDOG_TMO_MS 3000U

static os_task_t s_tcb;

/* 其他任务在合适位置调用此函数上报心跳 */
void task_wdg_feed(os_task_t *wdg_task, uint32_t flag) {
    os_evt_set(wdg_task, flag);
}

static int wdg_run(void *task, void *ptr) {
    os_begin(task);
    while (1) {
        /* 等待所有任务在 3s 内都上报一次心跳 */
        os_evt_wait_and(task, EVT_HB_ALL, OS_MS_TO_TICK(WATCHDOG_TMO_MS));

        if (os_error(task) == OS_R_TMO) {
            /* 超时：某任务卡死，上报并复位 */
            UART_Send_Data(&uart1, (uint8_t *)"[WDG] task hang! reset\r\n", 24);
            HAL_Delay(10);
            NVIC_SystemReset();
        }
        /* 正常：喂硬件看门狗 */
        os_port_watchdog_feed();
    }
    os_end(task);
}

void task_watchdog_init(void) {
    os_task_create(&s_tcb, wdg_run, NULL);
}
```

**优势**：硬件看门狗只由监控任务来喂，任意任务卡死都会触发复位；`os_evt_wait_and` 要求全部标志同时到达，无遗漏。

---

## 案例八：低功耗模式（空闲时进入 Sleep）

**展示特性**：os_run 空闲钩子 · 功耗优化

**场景**：所有任务都在等待时，CPU 进入 WFI（Wait For Interrupt）睡眠，中断（SysTick/UART）唤醒后继续调度。

```c
/* mic_os.c 中 os_run() 末尾已有空闲处理点，
   在 os_port.c 增加 os_port_idle_hook 即可 */

/* os_port.c 中增加 */
void os_port_idle_hook(void) {
    __WFI();    /* 所有任务均在等待时睡眠，SysTick 1ms 唤醒一次 */
}
```

> 注意：使用 WFI 时，确保 SysTick 正常运行以维持 tick 精度。DMA 传输期间不影响睡眠唤醒。

---

## 方案选型速查

| 场景 | 推荐机制 | 理由 |
|------|---------|------|
| 纯周期动作（采样、心跳、发送） | **软件定时器** | 无样板代码，回调短小 |
| 多步骤时序（命令→等待→读取） | **Protothread任务 + os_delay_ms** | 顺序代码替代状态机 |
| 跨任务事件通知（报警、触发） | **os_evt_set/wait** | 可在中断中安全调用 |
| 生产者-消费者数据流 | **os_sem_send/wait** | 流量控制，不丢数据 |
| 共享资源独占访问 | **os_mut_wait/release** | 防数据交错 |
| 系统健康监控 | **os_evt_wait_and + 硬件WDG** | 全任务心跳缺一不可 |
