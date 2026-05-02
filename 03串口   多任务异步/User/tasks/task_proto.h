#ifndef __TASK_PROTO_H
#define __TASK_PROTO_H

#include <stdint.h>

void task_proto_init(void);

/* 主动推送按键事件到 UART1（由按键回调内部调用，也可外部调用） */
void task_proto_key_push(uint8_t key_id, uint8_t event);

#endif /* __TASK_PROTO_H */
