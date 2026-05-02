/*
 * uart1_protocol.c — UART1 端口配置（自定义二进制帧）
 *
 * 帧格式：[0x5A][ADDR][FC][LEN][DATA...][CRC_L][CRC_H]
 *
 * ┌──────────────────────────────────────────────────────┐
 * │  【用户配置区 1/2】修改帧格式 → 改 s_cfg             │
 * │  【用户配置区 2/2】修改功能码 → 改 s_fc_table        │
 * └──────────────────────────────────────────────────────┘
 */

#include "protocol/uart1_protocol.h"
#include "protocol/handlers_common.h"
#include "usart/bsp_usart.h"
#include "usart/bsp_uart_tx.h"

/* ================================================================
 * 【用户配置区 1/2】帧格式描述
 *
 * 帧结构：[0x5A][ADDR][FC][LEN][DATA...][CRC_L][CRC_H]
 *  偏移：   0     1     2    3    4..N    N+1   N+2
 * ================================================================ */
static const ProtoCfg_t s_cfg = {
    .req_sof   = 0x5AU,    /* 请求帧头 */
    .rsp_sof   = 0xA5U,    /* 响应帧头 */
    .addr_pos  = 1U,
    .fc_pos    = 2U,
    .len_pos   = 3U,
    .len_size  = 1U,       /* 1字节长度字段 */
    .len_be    = 1U,       /* len_size=1 时忽略 */
    .len_incl  = 0U,       /* LEN 不含自身 */
    .data_pos  = 4U,
    .chk_type  = CHK_CRC16,
    .chk_from  = 0U,       /* CRC 从 SOF(0x5A) 起算 */
    .self_addr = 0x01U,
    .port_id   = 0x02U,
    .max_data  = 32U,
};

/* ================================================================
 * 【用户配置区 2/2】功能码注册表
 * 新增功能码：在 handlers_common.c 实现后在此加一行。
 * ================================================================ */
static const fc_desc_t s_fc_table[] = {
    { FC_PING,  0U,  0U,             fc_ping },
    { FC_PASS,  0U,  PROTO_MAX_DATA, fc_pass },
    { FC_ADC,   1U,  1U,             fc_adc  },
    { FC_KEY,   0U,  0U,             fc_key  },
    { FC_LED,   1U,  2U,             fc_led  },
};

/* ================================================================
 * 框架胶水（移植时只改 uart1_send_fn 内的发送调用）
 * ================================================================ */
static void uart1_send_fn(const uint8_t *buf, uint16_t len)
{
    uart_tx_send(&uart1.huart, buf, len);
}

static proto_inst_t s_inst = {
    .cfg      = &s_cfg,
    .fc_table = s_fc_table,
    .fc_count = (uint8_t)(sizeof(s_fc_table) / sizeof(s_fc_table[0])),
};

proto_inst_t *uart1_get_inst(void) { return &s_inst; }

void uart1_protocol_init(void)     { s_inst.send = uart1_send_fn; }

void uart1_protocol_process(const uint8_t *buf, uint16_t len)
{
    proto_process(&s_inst, buf, len);
}

/* UART1 专属：主动推送按键事件到主机 */
void uart1_key_push(uint8_t key_id, uint8_t event)
{
    uint8_t payload[2] = { key_id, event };
    proto_reply(&s_inst, s_cfg.self_addr, FC_KEY, payload, 2U);
}
