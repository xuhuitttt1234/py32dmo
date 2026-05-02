/*
 * handlers_common.h — 通用功能码常量 + 共享 handler 声明
 *
 * 各端口的 s_fc_table[] 直接引用此处声明的函数。
 * 如需为某端口定制某功能码的行为，在该端口的 uart_protocol.c 中
 * 本地实现一个同语义的 handler，替换 FC 表中的对应条目即可。
 * handlers_common.c 中的公共实现不受影响。
 */

#ifndef __HANDLERS_COMMON_H
#define __HANDLERS_COMMON_H

#include "protocol/proto_engine.h"

/* ================================================================
 * 通用功能码常量
 * 各端口默认使用此处的值；如需不同编号，在对应 uart_protocol.c 本地重定义。
 * ================================================================ */
#define FC_PING    0x01U   /* 心跳测试 */
#define FC_PASS    0x02U   /* 透传转发 */
#define FC_ADC     0x10U   /* 读取 ADC */
#define FC_KEY     0x20U   /* 按键状态/上报 */
#define FC_LED     0x30U   /* LED 控制 */

/* ================================================================
 * 通用 handler 声明（由 handlers_common.c 实现）
 * ================================================================ */
void fc_ping(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen);
void fc_pass(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen);
void fc_adc (const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen);
void fc_key (const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen);
void fc_led (const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen);

#endif /* __HANDLERS_COMMON_H */
