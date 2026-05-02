/*
 * uart1_protocol.h — UART1 协议模块对外接口
 */

#ifndef __UART1_PROTOCOL_H
#define __UART1_PROTOCOL_H

#include "protocol/proto_engine.h"

void          uart1_protocol_init(void);
void          uart1_protocol_process(const uint8_t *buf, uint16_t len);
proto_inst_t *uart1_get_inst(void);
void          uart1_key_push(uint8_t key_id, uint8_t event);

#endif /* __UART1_PROTOCOL_H */
