/*
 * uart2_protocol.c — UART2 端口配置（Modbus RTU 从站）
 *
 * 帧格式：[ADDR][FC][DATA...][CRC_L][CRC_H]（无帧头，无长度字段）
 *
 * ┌──────────────────────────────────────────────────────┐
 * │  【用户配置区 1/3】修改帧格式 → 改 s_cfg             │
 * │  【用户配置区 2/3】修改寄存器表 → 改 s_regs / REG_CNT│
 * │  【用户配置区 3/3】修改功能码 → 改 s_fc_table        │
 * └──────────────────────────────────────────────────────┘
 *
 * 已实现功能码：
 *   0x03  Read Holding Registers
 *   0x06  Write Single Register
 */

#include "protocol/uart2_protocol.h"
#include "usart/bsp_usart.h"
#include "usart/bsp_uart_tx.h"

/* ================================================================
 * 【用户配置区 1/3】帧格式描述（Modbus RTU）
 *
 * 帧结构：[ADDR][FC][DATA...][CRC_L][CRC_H]
 *  偏移：   0     1    2..N    N+1   N+2
 * ================================================================ */
static const ProtoCfg_t s_cfg = {
    .req_sof   = 0x00U,    /* 无帧头 */
    .rsp_sof   = 0x00U,
    .addr_pos  = 0U,
    .fc_pos    = 1U,
    .len_pos   = 0xFFU,    /* 无长度字段，由 IDLE 决定 */
    .len_size  = 1U,       /* len_pos=0xFF 时忽略 */
    .len_be    = 1U,       /* len_pos=0xFF 时忽略 */
    .len_incl  = 0U,
    .data_pos  = 2U,
    .chk_type  = CHK_CRC16,
    .chk_from  = 0U,       /* CRC 从 ADDR 起算 */
    .self_addr = 0x01U,    /* Modbus 从站地址 */
    .port_id   = 0x03U,
    .max_data  = 64U,
};

/* ================================================================
 * 【用户配置区 2/3】保持寄存器表
 *
 * 地址从 0 起，访问 s_regs[i] 对应 Modbus 地址 i。
 * ================================================================ */
#define REG_CNT  16U
static uint16_t s_regs[REG_CNT] = {0};

/* Modbus 异常码 */
#define MB_EXC_ILLEGAL_ADDR  0x02U
#define MB_EXC_ILLEGAL_VAL   0x03U

static void mb_exception(const proto_inst_t *inst, uint8_t addr,
                          uint8_t fc, uint8_t exc)
{
    /* Modbus 异常响应：FC | 0x80，单字节异常码 */
    proto_reply(inst, addr, (uint8_t)(fc | 0x80U), &exc, 1U);
}

/* ================================================================
 * 【用户配置区 3/3】功能码处理函数
 * ================================================================ */

/* 0x03 Read Holding Registers
 * 请求 DATA: [StartAddr_H][StartAddr_L][Qty_H][Qty_L]  (4字节)
 * 响应 DATA: [ByteCount][Reg1_H][Reg1_L]...[RegN_H][RegN_L]
 */
static void h_read_regs(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
                         const uint8_t *data, uint8_t dlen)
{
    uint16_t start = (uint16_t)((uint16_t)data[0] << 8 | data[1]);
    uint16_t qty   = (uint16_t)((uint16_t)data[2] << 8 | data[3]);

    if (qty == 0U || qty > REG_CNT || start + qty > REG_CNT) {
        mb_exception(inst, addr, fc, MB_EXC_ILLEGAL_ADDR);
        return;
    }

    uint8_t rsp[1U + REG_CNT * 2U];
    uint8_t pos = 0U;
    rsp[pos++] = (uint8_t)(qty * 2U);   /* ByteCount */
    for (uint16_t i = 0U; i < qty; i++) {
        rsp[pos++] = (uint8_t)(s_regs[start + i] >> 8);
        rsp[pos++] = (uint8_t)(s_regs[start + i] & 0xFFU);
    }
    proto_reply(inst, addr, fc, rsp, pos);
}

/* 0x06 Write Single Register
 * 请求 DATA: [RegAddr_H][RegAddr_L][Value_H][Value_L]  (4字节)
 * 响应 DATA: 回显请求 DATA
 */
static void h_write_reg(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
                         const uint8_t *data, uint8_t dlen)
{
    uint16_t reg_addr = (uint16_t)((uint16_t)data[0] << 8 | data[1]);
    uint16_t value    = (uint16_t)((uint16_t)data[2] << 8 | data[3]);

    if (reg_addr >= REG_CNT) {
        mb_exception(inst, addr, fc, MB_EXC_ILLEGAL_ADDR);
        return;
    }

    s_regs[reg_addr] = value;
    proto_reply(inst, addr, fc, data, 4U);   /* 回显 */
}

/* ================================================================
 * 功能码注册表
 * ================================================================ */
static const fc_desc_t s_fc_table[] = {
    { 0x03U, 4U, 4U, h_read_regs },   /* Read Holding Registers */
    { 0x06U, 4U, 4U, h_write_reg },   /* Write Single Register  */
};

/* ================================================================
 * 框架胶水
 * ================================================================ */
static void uart2_send_fn(const uint8_t *buf, uint16_t len)
{
    uart_tx_send(&uart2.huart, buf, len);
}

static proto_inst_t s_inst = {
    .cfg      = &s_cfg,
    .fc_table = s_fc_table,
    .fc_count = (uint8_t)(sizeof(s_fc_table) / sizeof(s_fc_table[0])),
};

proto_inst_t *uart2_get_inst(void) { return &s_inst; }

void uart2_protocol_init(void)     { s_inst.send = uart2_send_fn; }

void uart2_protocol_process(const uint8_t *buf, uint16_t len)
{
    proto_process(&s_inst, buf, len);
}

/* 读写寄存器的外部接口（供其他任务使用）*/
uint16_t uart2_reg_get(uint8_t idx)
{
    return (idx < REG_CNT) ? s_regs[idx] : 0U;
}

void uart2_reg_set(uint8_t idx, uint16_t val)
{
    if (idx < REG_CNT) s_regs[idx] = val;
}
