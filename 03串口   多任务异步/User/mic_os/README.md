# mic_os — 轻量级协作式嵌入式操作系统

基于 Protothread 的任务调度 + 软件定时器，专为资源有限的 MCU 设计。

## 文件结构

```
mic_os/
├── os_list.h     纯C链表 & 环形缓冲区，无任何硬件依赖
├── os_port.h     移植层接口声明
├── os_port.c     移植层实现（当前：PY32F0xx HAL）← 换平台只改这里
├── mic_os.h      OS 全部 API 声明
└── mic_os.c      OS 调度核心（纯逻辑，无 HAL 依赖）
```

## 移植到新 MCU（3步）

1. 复制 `os_list.h` / `mic_os.h` / `mic_os.c` —— **不需要任何修改**
2. 修改 `os_port.h` 中的 `#include` 和临界区宏
3. 重新实现 `os_port.c` 中的 5 个函数：

```c
void     os_port_init(void);           // 初始化定时器、看门狗
uint32_t os_port_tick_get(void);       // 返回系统 tick
void     os_port_watchdog_feed(void);  // 喂狗
void     os_port_delay_us(uint32_t);   // 微秒阻塞延时
void     os_port_delay_us_half(void);  // 半微秒延时
```

## 快速上手

```c
#include "mic_os.h"

/* 任务控制块（全局或静态） */
static os_task_t  blink_task;
static os_timer_t led_timer;

/* 定时器回调 */
void led_cb(void *timer, void *ptr) {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
}

/* 任务函数 */
int blink_task_func(void *task, void *ptr) {
    os_begin(task);

    /* 创建并启动 500ms 循环定时器 */
    os_timer_create(&led_timer, led_cb, NULL);
    os_timer_start(&led_timer, 500, 1, 0);

    while (1) {
        /* 等待 1000ms */
        os_delay(task, 1000);
        /* 做一些其他事情... */
    }

    os_end(task);
}

int main(void) {
    os_init();
    os_task_create(&blink_task, blink_task_func, NULL);
    while (1) {
        os_run();
    }
}
```

## API 速查

### 任务

| 函数 | 说明 |
|------|------|
| `os_task_create(task, f, ptr)` | 创建并启动任务 |
| `os_task_delete(task)` | 移除任务 |
| `os_begin(task)` | 任务函数开头 |
| `os_end(task)` | 任务函数结尾 |
| `os_exit(task, err)` | 提前退出任务 |
| `os_error(task)` | 获取最近等待结果 |

### 延时 & 等待（在任务内使用）

| 宏 | 说明 |
|----|------|
| `os_delay(task, ms)` | 等待 N 个 tick |
| `os_cond_wait(task, cond, timeout)` | 等待条件为真 |
| `os_task_yield(task)` | 主动让出本轮 CPU |
| `os_task_wait(task, other, timeout)` | 等待子任务完成 |

### 事件标志（可在中断中 set）

| 宏 | 说明 |
|----|------|
| `os_evt_set(task, flags)` | 设置事件（中断安全） |
| `os_evt_clr(task, flags)` | 清除事件 |
| `os_evt_wait_and(task, flags, to)` | 等待所有标志 |
| `os_evt_wait_or(task, flags, to)` | 等待任意标志 |
| `os_evt_get(task)` | 获取命中的标志 |

### 信号量 & 互斥量

| 宏 | 说明 |
|----|------|
| `os_sem_init(sem, count)` | 初始化信号量 |
| `os_sem_send(task, sem)` | 释放信号量 |
| `os_sem_wait(task, sem, timeout)` | 等待信号量 |
| `os_mut_init(mut)` | 初始化互斥量 |
| `os_mut_wait(task, mut, timeout)` | 加锁 |
| `os_mut_release(task, mut)` | 解锁 |

### 定时器

| 函数 | 说明 |
|------|------|
| `os_timer_create(t, f, ptr)` | 创建定时器 |
| `os_timer_start(t, interval, repeat, immediate)` | 启动 |
| `os_timer_reset(t)` | 重置起点 |
| `os_timer_stop(t)` | 暂停 |
| `os_timer_delete(t)` | 销毁 |

## 注意事项

- 任务函数内**不能使用局部变量跨越** `os_delay` / `os_cond_wait` 等挂起点，需改为静态变量
- `os_evt_set` / `os_sem_send` 可在中断中调用，其余 API 不可重入
- 所有超时单位为 **tick**，建议统一用 `OS_MS_TO_TICK(ms)` 换算，移植时只需改 `OS_TICK_HZ`
- 开启调试输出：编译时加 `-DOS_DEBUG`，可用 `dumphex()` 打印十六进制数据
- 查询当前任务/定时器数量：`os_task_count()` / `os_timer_count()`

---

## 完整示例

### 示例一：定时器 + 任务并行（LED 闪烁 + 串口心跳）

两个任务独立运行，互不干扰，展示基本调度结构。

```c
#include "mic_os.h"

static os_task_t  task_led;
static os_task_t  task_uart;
static os_timer_t timer_led;

/* 定时器回调：每 500ms 翻转 LED，在定时器中断上下文执行 */
void led_timer_cb(void *timer, void *ptr) {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
}

/* 任务1：启动 LED 定时器后进入低功耗等待 */
int task_led_func(void *task, void *ptr) {
    os_begin(task);

    os_timer_create(&timer_led, led_timer_cb, NULL);
    os_timer_start(&timer_led, OS_MS_TO_TICK(500), 1, 0);

    /* 任务完成使命，退出调度，定时器继续独立运行 */
    os_exit(task, OS_R_OK);

    os_end(task);
}

/* 任务2：每 2 秒发一次心跳日志 */
int task_uart_func(void *task, void *ptr) {
    os_begin(task);

    while (1) {
        printf("heartbeat\n");
        os_delay(task, OS_MS_TO_TICK(2000));
    }

    os_end(task);
}

int main(void) {
    os_init();
    os_task_create(&task_led,  task_led_func,  NULL);
    os_task_create(&task_uart, task_uart_func, NULL);
    while (1) {
        os_run();
    }
}
```

---

### 示例二：事件标志（中断通知任务）

按键中断触发，任务等待事件后响应，演示中断与任务的通信方式。

```c
#include "mic_os.h"

#define EVT_KEY_PRESS   0x01U

static os_task_t task_key;

/* 按键外部中断回调（HAL_GPIO_EXTI_Callback 或类似） */
void key_irq_handler(void) {
    /* 中断中安全调用 os_evt_set */
    os_evt_set(&task_key, EVT_KEY_PRESS);
}

int task_key_func(void *task, void *ptr) {
    static uint32_t press_count = 0;  /* 跨挂起点的变量必须是 static */

    os_begin(task);

    while (1) {
        /* 等待按键事件，超时 10 秒 */
        os_evt_wait_or(task, EVT_KEY_PRESS, OS_MS_TO_TICK(10000));

        if (os_error(task) == OS_R_OK) {
            press_count++;
            printf("key pressed, count=%lu\n", press_count);
        } else {
            /* 超时：10 秒内没有按键 */
            printf("no key for 10s\n");
        }
    }

    os_end(task);
}

int main(void) {
    os_init();
    os_task_create(&task_key, task_key_func, NULL);
    while (1) {
        os_run();
    }
}
```

---

### 示例三：信号量（中断 → 任务数据传递）

UART 接收中断每收到一帧数据就释放信号量，处理任务等待信号量后处理数据。

```c
#include "mic_os.h"

static os_task_t   task_uart_rx;
static os_semaphore sem_rx = 0;
static uint8_t     rx_buf[64];
static uint8_t     rx_len = 0;

/* UART 接收完成中断 */
void uart_rx_complete_irq(uint8_t *data, uint8_t len) {
    memcpy(rx_buf, data, len);
    rx_len = len;
    /* 中断中安全释放信号量 */
    os_sem_send(&task_uart_rx, sem_rx);
}

int task_uart_rx_func(void *task, void *ptr) {
    os_begin(task);

    while (1) {
        /* 等待数据到达，超时 5 秒 */
        os_sem_wait(task, sem_rx, OS_MS_TO_TICK(5000));

        if (os_error(task) == OS_R_OK) {
            /* 处理数据 */
            dumphex("rx", rx_buf, rx_len);
        }
    }

    os_end(task);
}

int main(void) {
    os_init();
    os_sem_init(sem_rx, 0);
    os_task_create(&task_uart_rx, task_uart_rx_func, NULL);
    while (1) {
        os_run();
    }
}
```

---

### 内存占用参考（PY32F0xx，优化等级 -O1）

| 项目 | RAM |
|------|-----|
| 每个 `os_task_t` | 28 字节 |
| 每个 `os_timer_t` | 20 字节 |
| 典型配置（4任务 + 4定时器） | < 200 字节 |
| OS 核心代码（ROM） | 约 1.5~2 KB |

