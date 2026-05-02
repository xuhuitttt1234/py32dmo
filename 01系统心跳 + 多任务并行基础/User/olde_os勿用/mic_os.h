/*
 * mic_os.h
 *
 *  Created on: 2023-01-04
 *      Author: xiuluo
 */

#ifndef __MY_SIMPLE_OS_H__
#define __MY_SIMPLE_OS_H__

#include <stddef.h>
#include <stdint.h>
#include "py32f0xx_hal.h"  // 若用STM32F0替换为 stm32f0xx_hal.h

/* list */
#define LIST_CONCAT2(s1, s2)            s1##s2
#define LIST_CONCAT(s1, s2)             LIST_CONCAT2(s1, s2)
#define LIST(name) \
        static void *LIST_CONCAT(name, _list) = NULL; \
        static list_t name = (list_t)&LIST_CONCAT(name, _list)

struct list { struct list *next; };
typedef void ** list_t;

static inline void list_init(list_t list) {
    *list = NULL;
}

static inline void *list_head(list_t list) {
    return *list;
}

static inline void *list_tail(list_t list) {
    struct list *l;
    if (*list == NULL) { return NULL; }
    for (l = *list; l->next != NULL; l = l->next) { }
    return l;
}

static inline void *list_pop(list_t list) {
    struct list *l;
    l = *list;
    if (*list != NULL) { *list = ((struct list *)*list)->next; }
    return l;
}

static inline void list_remove(list_t list, void *item) {
    struct list *l, *r;
    if (*list == NULL) { return; }
    r = NULL;
    for (l = *list; l != NULL; l = l->next) {
        if (l == item) {
            if (r == NULL) { *list = l->next; } /* First on list */
            else { r->next = l->next; } /* Not first on list */
            l->next = NULL;
            return;
        }
        r = l;
    }
}

static inline int list_length(list_t list) {
    struct list *l;
    int n = 0;
    for (l = *list; l != NULL; l = l->next) { ++n; }
    return n;
}

static inline void list_add(list_t list, void *item) {
    struct list *l;
    /* Make sure not to add the same element twice */
    list_remove(list, item);
    ((struct list *)item)->next = NULL;
    l = list_tail(list);
    if (l == NULL) { *list = item; }
    else { l->next = item; }
}

/* ringbuf */
struct ringbuf { uint8_t *data; uint16_t mask; uint16_t put_ptr; uint16_t get_ptr; };

/* The size of the ring buffer must be a power of two and cannot be larger than 128 bytes */
static inline void ringbuf_init(struct ringbuf *r, uint8_t *data, uint16_t size) {
    r->data = data; r->mask = size - 1; r->put_ptr = 0; r->get_ptr = 0;
}

static inline int ringbuf_put(struct ringbuf *r, uint8_t c) {
    if (((r->put_ptr - r->get_ptr) & r->mask) == r->mask) { return 0; }
    r->data[r->put_ptr] = c; r->put_ptr = (r->put_ptr + 1) & r->mask; return 1;
}

static inline int ringbuf_get(struct ringbuf *r, unsigned char *c) {
    if (((r->put_ptr - r->get_ptr) & r->mask) > 0) { *c = r->data[r->get_ptr]; r->get_ptr = (r->get_ptr + 1) & r->mask; return 0; }
    else { return -1; }
}

static inline int ringbuf_size(struct ringbuf *r) {
    return r->mask + 1;
}

static inline int ringbuf_elements(struct ringbuf *r) {
    return (r->put_ptr - r->get_ptr) & r->mask;
}
            
#define OS_R_OK                         0x00
#define OS_R_TMO                        0x01
#define OS_R_ERR                        0x02

typedef uint32_t os_semaphore;
typedef uint8_t  os_mutex;

typedef struct {
    void *next;
    uint32_t start;    // 计时开始时间
    uint32_t interval; // 计时间隔时间
    void (*f)(void *, void *); // 回调函数
    void *ptr;         // 回调函数参数
    uint8_t en;        // 是否使能
    uint8_t repeat;    // 是否循环
    uint8_t created;   // 是否创建
    uint8_t reserved;  // 保留
} os_timer_t;

typedef struct os_task_t {
    void *next;
    uint32_t lc;
    int (*f)(void *, void *);
    void *ptr;
    uint32_t events;
    uint32_t waits;
    uint32_t timestamp;
    uint8_t  result;
    uint8_t  yield_flag;
    uint8_t  created;
} os_task_t;

/* protothread */
#define OS_WAITING                      0
#define OS_YIELDED                      1
#define OS_EXITED                       2
#define OS_ENDED                        3

#define LC_RESUME_LABEL(s) \
        do { \
            if(s != NULL) { \
                goto *s; \
            } \
        } while(0)
#define LC_CONCAT2(s1, s2)              s1##s2
#define LC_CONCAT(s1, s2)               LC_CONCAT2(s1, s2)
#define LC_SET_LABEL(s) \
        do { \
            LC_CONCAT(LC_LABEL, __LINE__): \
            (s) = &&LC_CONCAT(LC_LABEL, __LINE__); \
        } while(0)

#define os_task(task)                   ((os_task_t *)(task))
#define os_begin(task)                  { os_task(task)->yield_flag = 1; switch (os_task(task)->lc) { case 0:
#define os_end(task)                    } os_task(task)->yield_flag = 0; os_task(task)->lc = 0; return OS_ENDED; }
#define os_exit(task, err_code)         do { os_task(task)->lc = 0; os_task(task)->result = err_code; return OS_EXITED; } while(0)

uint32_t os_time_get(void);
void DELAY_US(void);
void DELAY_US_HALF(void);
void DELAY_US_EX(uint32_t tick);

#define os_evt_clr(task, clear_flags)   (os_task(task)->events &= ~clear_flags)
#define os_evt_get(task)                (os_task(task)->waits)
#define os_evt_set(task, event_flags)   (os_task(task)->events |= event_flags)
#define os_evt_wait_and(task, wait_flags, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if ((os_task(task)->events & wait_flags) == wait_flags) { \
                    os_task(task)->events &= ~wait_flags; \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)
#define os_evt_wait_or(task, wait_flags, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (os_task(task)->events & wait_flags) { \
                    os_task(task)->waits = os_task(task)->events & wait_flags; \
                    os_task(task)->events &= ~wait_flags; \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)

#define os_sem_init(sem, count)         (sem = count)
#define os_sem_send(task, sem)          (sem += 1)
#define os_sem_wait(task, sem, timeout) \
        do {\
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (sem) { \
                    sem -= 1; \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)

#define os_mut_init(mut)                (mut = 0)
#define os_mut_wait(task, mut, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (mut == 0) { \
                    mut = 1; \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)
#define os_mut_release(task, mut)       (mut = 0)
        
#define os_delay(task, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (os_time_get() - os_task(task)->timestamp < timeout) { \
                    return OS_WAITING; \
                } \
        } while(0)
        
#define os_cond_wait(task, cond, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (cond) { \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)
        
#define os_task_wait(task, other, timeout) \
        do { \
            os_task(task)->timestamp = os_time_get(); \
            os_task(other)->lc = 0; \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (os_task(other)->f(os_task(other), os_task(other)->ptr) >= OS_EXITED) { \
                    os_task(task)->result = OS_R_OK; \
                } else if (os_time_get() - os_task(task)->timestamp > timeout) { \
                    os_task(task)->result = OS_R_TMO; \
                } else { \
                    return OS_WAITING; \
                } \
        } while(0)
#define os_task_yield(task) \
        do { \
            os_task(task)->yield_flag = 0; \
            os_task(task)->lc = __LINE__; \
            case __LINE__: \
                if (os_task(task)->yield_flag == 0) { \
                    return OS_YIELDED; \
                } \
        } while(0)

#define os_error(task)                  (os_task(task)->result)

/* 错误处理函数声明 */
void Error_Handler(void);

void dumphex(char *s, uint8_t *data, uint32_t size);

void os_init(void);
void os_run(void);

void os_timer_create(os_timer_t *timer, void (*f)(void *, void *), void *ptr);
void os_timer_start (os_timer_t *timer, uint32_t interval, uint8_t repeat, uint8_t immediate);
void os_timer_reset (os_timer_t *timer);
void os_timer_stop  (os_timer_t *timer);
void os_timer_delete(os_timer_t *timer);

void os_task_create(os_task_t *task, int (*f)(void *, void *), void *ptr);
void os_task_delete(os_task_t *task);

#endif /* __MY_SIMPLE_OS_H__ */