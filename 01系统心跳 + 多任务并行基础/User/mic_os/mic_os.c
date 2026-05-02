/*
 * mic_os.c — 轻量级协作式 OS 核心
 *
 * 职责：任务调度、软件定时器管理
 * 硬件操作全部通过 os_port.h 接口委托给移植层，本文件无任何 HAL 依赖。
 */

#include "mic_os.h"

/* ================================================================
 * 链表
 * ================================================================ */
LIST(os_timer_list);
LIST(os_task_list);

/* 遍历时的当前指针（模块私有） */
static os_timer_t *curr_timer = NULL;
static os_task_t  *curr_task  = NULL;

/* ================================================================
 * 初始化
 * ================================================================ */

void os_init(void) {
    os_port_init();           /* 硬件初始化全部在移植层完成 */
    list_init(os_timer_list);
    list_init(os_task_list);
}

/* ================================================================
 * 主循环（在 while(1) 中持续调用）
 * ================================================================ */

void os_run(void) {
    /* 1. 喂狗 */
    os_port_watchdog_feed();

    /* 2. 只取一次 tick，避免定时器遍历过程中时间跳变 */
    uint32_t now = os_port_tick_get();

    /* 3. 定时器处理
     *    注意：提前保存 next 指针，防止回调内调用 os_timer_delete()
     *    导致当前节点的 next 被清零而丢失后续节点。
     *    回调在修改 en 之后执行，os_timer_delete 在回调内调用是安全的。
     */
    curr_timer = list_head(os_timer_list);
    while (curr_timer != NULL) {
        os_timer_t *next = curr_timer->next;

        if (curr_timer->en &&
            (now - curr_timer->start) >= curr_timer->interval) {

            curr_timer->start += curr_timer->interval;  /* 保持绝对时间对齐，避免累积误差 */
            if (!curr_timer->repeat) curr_timer->en = 0;
            if (curr_timer->f) curr_timer->f(curr_timer, curr_timer->ptr);
        }

        curr_timer = next;
    }

    /* 4. 任务处理
     *    同样提前保存 next，防止任务函数内 os_task_delete 影响遍历
     */
    curr_task = list_head(os_task_list);
    while (curr_task != NULL) {
        os_task_t *next = curr_task->next;

        if (curr_task->f(curr_task, curr_task->ptr) >= OS_EXITED) {
            list_remove(os_task_list, curr_task);
        }

        curr_task = next;
    }
}

/* ================================================================
 * 定时器 API
 * ================================================================ */

void os_timer_create(os_timer_t *timer, void (*f)(void *, void *), void *ptr) {
    if (timer->created) return;     /* 防止重复创建 */

    timer->start    = 0;
    timer->interval = 0;
    timer->f        = f;
    timer->ptr      = ptr;
    timer->en       = 0;
    timer->repeat   = 0;
    timer->created  = 1;
    timer->reserved = 0;

    list_add(os_timer_list, timer);
}

void os_timer_start(os_timer_t *timer, uint32_t interval, uint8_t repeat, uint8_t immediate) {
    timer->interval = interval;
    timer->repeat   = repeat;
    timer->en       = 1;
    timer->start    = os_port_tick_get();
    if (immediate) timer->start -= interval;  /* 使 now-start >= interval 立即成立 */
}

void os_timer_reset(os_timer_t *timer) {
    timer->start = os_port_tick_get();
}

void os_timer_stop(os_timer_t *timer) {
    timer->en = 0;
}

void os_timer_delete(os_timer_t *timer) {
    timer->en      = 0;
    timer->created = 0;
    list_remove(os_timer_list, timer);
}

/* ================================================================
 * 任务 API
 * ================================================================ */

void os_task_create(os_task_t *task, int (*f)(void *, void *), void *ptr) {
    if (task->created) return;      /* 防止重复创建 */

    task->created   = 1;
    task->lc        = 0;
    task->f         = f;
    task->ptr       = ptr;
    task->events    = 0;
    task->waits     = 0;
    task->timestamp = 0;
    task->result    = OS_R_OK;
    task->yield_flag = 0;
    task->reserved  = 0;

    list_add(os_task_list, task);
}

void os_task_delete(os_task_t *task) {
    task->created = 0;
    list_remove(os_task_list, task);
}

/* ================================================================
 * 统计接口（调试用）
 * ================================================================ */

int os_timer_count(void) {
    return list_length(os_timer_list);
}

int os_task_count(void) {
    return list_length(os_task_list);
}

/* ================================================================
 * 调试工具
 * ================================================================ */

#ifdef OS_DEBUG
#include <stdio.h>
void dumphex(const char *label, const uint8_t *data, uint32_t size) {
    printf("%s: ", label);
    for (uint32_t i = 0; i < size; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}
#endif
