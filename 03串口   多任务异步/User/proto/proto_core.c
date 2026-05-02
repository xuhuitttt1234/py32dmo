/*
 * proto_core.c — 协议引擎（帧编解码 + FC 表分发）
 *
 * 【职责】
 *   1. Modbus CRC16 计算
 *   2. 把原始字节流编码成协议帧（proto_send / proto_forward）
 *   3. 把接收到的字节块解析、校验，并按 FC 表分发给对应的业务 handler
 *
 * 【不负责的事】
 *   - 不知道硬件叫什么（USART1/USART2），只调用函数指针 port->send
 *   - 不知道业务逻辑（ADC 怎么读，LED 怎么控制），那是 proto_handlers.c 的事
 *   - 不知道调度系统（mic_os），只在被调用时工作，执行完立即返回
 *
 * 【可移植性】
 *   换芯片：不需要改这个文件
 *   换协议格式：只改此文件的 encode_send / proto_process
 *   加新功能码：只改 proto_handlers.c 的 g_fc_table
 */

#include "proto/proto_core.h"
#include <string.h>

/* ================================================================
 * CRC16 计算（Modbus 标准算法，半字节查表法）
 *
 * 覆盖范围：SOF 到 DATA 末尾（即 buf[0] 到 buf[3+dlen]），共 4+dlen 字节。
 * 初始值：0xFFFF，多项式：0xA001（LSB 优先）。
 *
 * 为什么用半字节查表而不是全字节查表？
 *   全字节表需要 512 字节 Flash，半字节表只需 32 字节，
 *   PY32F030 Flash 资源有限，用小表更合理。
 * ================================================================ */
static const uint16_t s_crc_tab[16] = {
    0x0000U, 0xCC01U, 0xD801U, 0x1400U,
    0xF001U, 0x3C00U, 0x2800U, 0xE401U,
    0xA001U, 0x6C00U, 0x7800U, 0xB401U,
    0x5000U, 0x9C01U, 0x8801U, 0x4400U,
};

static uint16_t crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFU;
    while (len--) {
        uint8_t ch = *data++;
        crc = s_crc_tab[(ch ^ crc) & 0x0FU] ^ (crc >> 4);  /* 低 4 位 */
        crc = s_crc_tab[((ch >> 4) ^ crc) & 0x0FU] ^ (crc >> 4);  /* 高 4 位 */
    }
    return crc;
}

/* ================================================================
 * 内部：编码一帧并通过指定端口发出
 *
 * 参数 sof 决定帧类型：
 *   PROTO_SOF_RSP (0xA5) → 响应帧，用于回复主机
 *   PROTO_SOF_REQ (0x5A) → 请求帧，用于透传转发
 *
 * 整个过程在函数栈上完成，无动态内存分配。
 * ================================================================ */
static void encode_send(const proto_port_t *port,
                        uint8_t sof,
                        uint8_t addr, uint8_t fc,
                        const uint8_t *data, uint8_t dlen)
{
    uint8_t  buf[6U + PROTO_MAX_DATA];  /* 最大帧：6字节头尾 + 32字节数据 */
    uint16_t crc;

    if (dlen > PROTO_MAX_DATA) return;  /* 数据太长，拒绝 */

    /* 按协议格式填充帧头 */
    buf[0] = sof;
    buf[1] = addr;
    buf[2] = fc;
    buf[3] = dlen;
    if (dlen && data) memcpy(&buf[4], data, dlen);

    /* 计算并附加 CRC（小端序：低字节在前）*/
    crc = crc16(buf, (uint16_t)(4U + dlen));
    buf[4U + dlen] = (uint8_t)(crc & 0xFFU);   /* CRC 低字节 */
    buf[5U + dlen] = (uint8_t)(crc >> 8);       /* CRC 高字节 */

    /* 通过硬件抽象接口发出，不直接调用 BSP 函数 */
    port->send(buf, (uint16_t)(6U + dlen));
}

/* ================================================================
 * 对外接口：发送响应帧（MCU → 主机）
 * ================================================================ */
void proto_send(const proto_port_t *port,
                uint8_t addr, uint8_t fc,
                const uint8_t *data, uint8_t dlen)
{
    encode_send(port, PROTO_SOF_RSP, addr, fc, data, dlen);
}

/* ================================================================
 * 对外接口：透传转发（以请求帧格式发给对端口）
 * ================================================================ */
void proto_forward(const proto_port_t *dst,
                   uint8_t addr, uint8_t fc,
                   const uint8_t *data, uint8_t dlen)
{
    encode_send(dst, PROTO_SOF_REQ, addr, fc, data, dlen);
}

/* ================================================================
 * 内部工具：发送一个"错误"响应帧
 * 格式：DATA = [错误码]，长度 1 字节
 * ================================================================ */
static void reply_error(const proto_port_t *port,
                        uint8_t addr, uint8_t fc, uint8_t err_code)
{
    proto_send(port, addr, fc, &err_code, 1U);
}

/* ================================================================
 * 核心函数：解析并处理一帧数据
 *
 * 什么时候调用：
 *   task_proto.c 的 5ms 定时器检测到 DMA+IDLE 接收完成后调用。
 *   buf 就是 DMA 缓冲区，len 是 IDLE 中断测到的有效字节数。
 *
 * 处理步骤（任何一步失败就停下来）：
 *   Step 1: 基础长度检查，防止访问越界
 *   Step 2: 只处理"请求帧"（SOF=0x5A），忽略响应帧防止回声干扰
 *   Step 3: 地址匹配，支持多机总线（地址不符则静默丢弃）
 *   Step 4: CRC 校验，帧损坏时回 ERR_CRC 告知主机
 *   Step 5: FC 表查找 + dlen 范围校验
 *   Step 6: 调用业务 handler
 * ================================================================ */
void proto_process(const proto_port_t *port,
                   const uint8_t *buf, uint16_t len,
                   uint8_t self_addr)
{
    uint8_t  dlen, fc, addr, i;
    uint16_t crc_recv, crc_calc;
    proto_frame_t f;

    /* Step 1: 最短帧 = SOF(1)+ADDR(1)+FC(1)+LEN(1)+CRC(2) = 6 字节 */
    if (len < 6U) return;

    dlen = buf[3];
    if (dlen > PROTO_MAX_DATA) return;          /* LEN 字段值非法 */
    if (len < (uint16_t)(6U + dlen)) return;    /* 实际收到的比声称的短 */

    /* Step 2: 只响应请求帧，避免处理自己发出的响应帧（总线环境）*/
    if (buf[0] != PROTO_SOF_REQ) return;

    addr = buf[1];
    fc   = buf[2];

    /* Step 3: 地址过滤（多机总线场景下只响应本机地址）*/
    if (addr != self_addr) return;

    /* Step 4: CRC 校验（SOF → DATA 末尾）*/
    crc_recv = (uint16_t)buf[4U + dlen] | ((uint16_t)buf[5U + dlen] << 8);
    crc_calc = crc16(buf, (uint16_t)(4U + dlen));
    if (crc_recv != crc_calc) {
        reply_error(port, addr, fc, PROTO_ERR_CRC);
        return;
    }

    /* Step 5: FC 表线性查找（功能码数量少，不需要哈希）*/
    for (i = 0U; i < g_fc_table_len; i++) {
        if (g_fc_table[i].fc != fc) continue;

        /* dlen 范围校验由框架统一完成，handler 内部不需要重复判断 */
        if (dlen < g_fc_table[i].min_dlen || dlen > g_fc_table[i].max_dlen) {
            reply_error(port, addr, fc, PROTO_ERR_PARAM);
            return;
        }

        /* Step 6: 组装帧结构体，调用对应业务 handler */
        f.sof  = buf[0];
        f.addr = addr;
        f.fc   = fc;
        f.len  = dlen;
        if (dlen) memcpy(f.data, &buf[4], dlen);

        g_fc_table[i].handler(&f, port);
        return;
    }

    /* 没找到匹配的 FC */
    reply_error(port, addr, fc, PROTO_ERR_FC);
}
