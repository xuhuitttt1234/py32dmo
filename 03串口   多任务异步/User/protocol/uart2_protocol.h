/*
 * uart2_protocol.h — UART2 协议模块对外接口（Modbus RTU 从站）
 */

#ifndef __UART2_PROTOCOL_H
#define __UART2_PROTOCOL_H

#include "protocol/proto_engine.h"

void          uart2_protocol_init(void);
void          uart2_protocol_process(const uint8_t *buf, uint16_t len);
proto_inst_t *uart2_get_inst(void);

/* 寄存器表外部访问接口 */
uint16_t uart2_reg_get(uint8_t idx);
void     uart2_reg_set(uint8_t idx, uint16_t val);

#endif /* __UART2_PROTOCOL_H */
