#ifndef __OS_LIST_H__
#define __OS_LIST_H__

#include <stdint.h>

/*
 * os_list.h — 链表 & 环形缓冲区
 * 纯C实现，无任何硬件依赖，可独立复用于任何平台。
 */

/* ================================================================
 * 单向链表
 * ================================================================ */

#define LIST_CONCAT2(s1, s2)    s1##s2
#define LIST_CONCAT(s1, s2)     LIST_CONCAT2(s1, s2)

/**
 * 声明一个链表变量（静态存储）
 * 用法：LIST(my_list);
 */
#define LIST(name) \
        static void *LIST_CONCAT(name, _list) = NULL; \
        static list_t name = (list_t)&LIST_CONCAT(name, _list)

struct list { struct list *next; };
typedef void **list_t;

static inline void list_init(list_t list) {
    *list = NULL;
}

static inline void *list_head(list_t list) {
    return *list;
}

static inline void *list_tail(list_t list) {
    struct list *l;
    if (*list == NULL) return NULL;
    for (l = *list; l->next != NULL; l = l->next) { }
    return l;
}

static inline void *list_pop(list_t list) {
    struct list *l = *list;
    if (*list != NULL) *list = ((struct list *)*list)->next;
    return l;
}

static inline void list_remove(list_t list, void *item) {
    struct list *l, *r = NULL;
    if (*list == NULL) return;
    for (l = *list; l != NULL; l = l->next) {
        if (l == item) {
            if (r == NULL) *list = l->next;
            else           r->next = l->next;
            l->next = NULL;
            return;
        }
        r = l;
    }
}

static inline int list_length(list_t list) {
    struct list *l;
    int n = 0;
    for (l = *list; l != NULL; l = l->next) ++n;
    return n;
}

/**
 * 尾部追加，防止重复插入同一节点
 */
static inline void list_add(list_t list, void *item) {
    struct list *l;
    list_remove(list, item);
    ((struct list *)item)->next = NULL;
    l = list_tail(list);
    if (l == NULL) *list = item;
    else           l->next = item;
}

/* ================================================================
 * 环形缓冲区
 * size 必须是 2 的幂次方（实际最大由 put_ptr/get_ptr 的 uint16_t 决定，上限 32768）
 * ================================================================ */

struct ringbuf {
    uint8_t  *data;
    uint16_t  mask;
    uint16_t  put_ptr;
    uint16_t  get_ptr;
};

#include "os_assert.h"   /* for OS_ASSERT */

static inline void ringbuf_init(struct ringbuf *r, uint8_t *data, uint16_t size) {
    OS_ASSERT(size >= 2 && (size & (size - 1)) == 0);  /* size 必须是 2 的幂 */
    r->data    = data;
    r->mask    = size - 1;
    r->put_ptr = 0;
    r->get_ptr = 0;
}

/** 写入一字节，返回 1 成功，0 已满 */
static inline int ringbuf_put(struct ringbuf *r, uint8_t c) {
    if (((r->put_ptr - r->get_ptr) & r->mask) == r->mask) return 0;
    r->data[r->put_ptr] = c;
    r->put_ptr = (r->put_ptr + 1) & r->mask;
    return 1;
}

/** 读取一字节，返回 0 成功，-1 为空 */
static inline int ringbuf_get(struct ringbuf *r, uint8_t *c) {
    if (((r->put_ptr - r->get_ptr) & r->mask) == 0) return -1;
    *c = r->data[r->get_ptr];
    r->get_ptr = (r->get_ptr + 1) & r->mask;
    return 0;
}

static inline int ringbuf_size(struct ringbuf *r) {
    return r->mask + 1;
}

static inline int ringbuf_elements(struct ringbuf *r) {
    return (r->put_ptr - r->get_ptr) & r->mask;
}

static inline int ringbuf_empty(struct ringbuf *r) {
    return r->put_ptr == r->get_ptr;
}

#endif /* __OS_LIST_H__ */
