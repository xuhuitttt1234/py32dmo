/*
 * proto_engine.h — 通用协议引擎接口
 *
 * 普通用户不需要修改本文件。
 * 修改协议帧格式：改 uart_protocol.c 中的 ProtoCfg_t。
 * 修改功能码逻辑：改 uart_protocol.c 中的 FC 表和 handler 函数。
 */

#ifndef __PROTO_ENGINE_H
#define __PROTO_ENGINE_H

#include "protocol/protocol_config.h"

/* ================================================================
 * 前置声明（handler 函数签名与 proto_inst_t 互相引用）
 * ================================================================ */
struct proto_inst_s;

/* ================================================================
 * FC handler 函数指针类型
 * ================================================================ */
typedef void (*fc_handler_fn)(
    const struct proto_inst_s *inst,
    uint8_t addr, uint8_t fc,
    const uint8_t *data, uint8_t dlen
);

/* ================================================================
 * FC 描述符（功能码注册表的一行）
 *
 * 格式：{ 功能码, DATA最少字节, DATA最多字节, 处理函数 }
 * 引擎在调用 handler 前已验证 dlen 范围，handler 内无需再判。
 * ================================================================ */
typedef struct {
    uint8_t       fc;
    uint8_t       min_dlen;
    uint8_t       max_dlen;
    fc_handler_fn handler;
} fc_desc_t;

/* ================================================================
 * 协议实例（每个 UART 端口对应一个）
 * ================================================================ */
typedef struct proto_inst_s {
    const ProtoCfg_t  *cfg;         /* 帧格式配置（指向只读常量）*/
    const fc_desc_t   *fc_table;    /* FC 注册表 */
    uint8_t            fc_count;    /* FC 表条目数 */

    /* 自由口回调（fc_table=NULL 时有效，收到原始数据直接回调）*/
    void (*free_rx_cb)(const uint8_t *buf, uint16_t len);

    /* 透传对端（PASS 功能码使用）*/
    struct proto_inst_s *peer;

    /* 硬件发送接口（由 uart_protocol_init 注入）*/
    void (*send)(const uint8_t *buf, uint16_t len);
} proto_inst_t;

/* ================================================================
 * 引擎对外接口
 * ================================================================ */

/* 解析并分发一帧（由 5ms 轮询定时器调用）*/
void proto_process(proto_inst_t *inst, const uint8_t *buf, uint16_t len);

/* 发送响应帧（由 handler 调用）*/
void proto_reply(const proto_inst_t *inst,
                 uint8_t addr, uint8_t fc,
                 const uint8_t *data, uint8_t dlen);

/* 发送单字节错误帧（快捷接口）*/
void proto_reply_error(const proto_inst_t *inst,
                       uint8_t addr, uint8_t fc, uint8_t err_code);

/* 透传转发到对端口（以请求帧格式发出）*/
void proto_forward(const proto_inst_t *dst,
                   uint8_t addr, uint8_t fc,
                   const uint8_t *data, uint8_t dlen);

#endif /* __PROTO_ENGINE_H */
