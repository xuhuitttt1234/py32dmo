/*
 * proto_engine.c — 通用协议引擎实现
 *
 * 职责：根据 ProtoCfg_t 描述自动完成帧解析、校验、FC 分发、帧编码。
 * 不包含业务逻辑，不依赖具体硬件，不感知协议类型。
 * 普通用户不需要修改本文件。
 */

#include "protocol/proto_engine.h"
#include <string.h>

/* ================================================================
 * 校验算法
 * ================================================================ */

/* CRC16 Modbus（多项式 0xA001，初值 0xFFFF，LSB 优先，半字节查表）*/
static const uint16_t s_crc16_tab[16] = {
    0x0000U, 0xCC01U, 0xD801U, 0x1400U,
    0xF001U, 0x3C00U, 0x2800U, 0xE401U,
    0xA001U, 0x6C00U, 0x7800U, 0xB401U,
    0x5000U, 0x9C01U, 0x8801U, 0x4400U,
};

static uint16_t calc_crc16(const uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFFU;
    while (len--) {
        uint8_t ch = *buf++;
        crc = s_crc16_tab[(ch ^ crc) & 0x0FU] ^ (crc >> 4);
        crc = s_crc16_tab[((ch >> 4) ^ crc) & 0x0FU] ^ (crc >> 4);
    }
    return crc;
}

/* CRC8 SMBUS（多项式 0x07，初值 0x00）*/
static uint8_t calc_crc8(const uint8_t *buf, uint16_t len)
{
    uint8_t crc = 0x00U;
    while (len--) {
        crc ^= *buf++;
        for (uint8_t i = 0U; i < 8U; i++) {
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x07U)
                                 : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

static uint8_t calc_xor(const uint8_t *buf, uint16_t len)
{
    uint8_t v = 0U;
    while (len--) v ^= *buf++;
    return v;
}

static uint8_t calc_sum(const uint8_t *buf, uint16_t len)
{
    uint8_t v = 0U;
    while (len--) v += *buf++;
    return v;
}

static uint8_t chk_size(chk_type_t t)
{
    return (t == CHK_CRC16) ? 2U : (t == CHK_NONE ? 0U : 1U);
}

static uint8_t verify_chk(chk_type_t type, const uint8_t *buf, uint16_t len,
                            const uint8_t *expected)
{
    if (type == CHK_NONE)  return 1U;
    if (type == CHK_CRC16) {
        uint16_t calc = calc_crc16(buf, len);
        uint16_t recv = (uint16_t)expected[0] | ((uint16_t)expected[1] << 8);
        return (calc == recv) ? 1U : 0U;
    }
    if (type == CHK_CRC8)  return (calc_crc8(buf, len) == expected[0]) ? 1U : 0U;
    if (type == CHK_XOR)   return (calc_xor(buf, len)  == expected[0]) ? 1U : 0U;
    if (type == CHK_SUM)   return (calc_sum(buf, len)   == expected[0]) ? 1U : 0U;
    return 0U;
}

static void append_chk(chk_type_t type, const uint8_t *buf,
                        uint8_t from, uint8_t to, uint8_t *out)
{
    uint16_t len = (uint16_t)(to - from);
    if (type == CHK_CRC16) {
        uint16_t crc = calc_crc16(&buf[from], len);
        out[0] = (uint8_t)(crc & 0xFFU);
        out[1] = (uint8_t)(crc >> 8);
    } else if (type == CHK_CRC8) {
        out[0] = calc_crc8(&buf[from], len);
    } else if (type == CHK_XOR) {
        out[0] = calc_xor(&buf[from], len);
    } else if (type == CHK_SUM) {
        out[0] = calc_sum(&buf[from], len);
    }
}

/* ================================================================
 * 内部：编码帧并发送
 *
 * 帧字段顺序（适用于绝大多数二进制协议）：
 *   [SOF] ADDR FC [LEN] DATA [CHK]
 *   SOF / LEN 有无由 ProtoCfg_t 决定，引擎自动适配。
 * ================================================================ */
static void encode_and_send(const proto_inst_t *inst, uint8_t sof,
                             uint8_t addr, uint8_t fc,
                             const uint8_t *data, uint8_t dlen)
{
    const ProtoCfg_t *cfg = inst->cfg;
    uint8_t buf[7U + PROTO_MAX_DATA];   /* SOF+ADDR+FC+LEN(最多2字节)+DATA+CRC16 */
    uint8_t pos = 0U;

    if (dlen > cfg->max_data) return;

    if (sof != 0x00U) buf[pos++] = sof;
    buf[pos++] = addr;
    buf[pos++] = fc;
    if (cfg->len_pos != 0xFFU) {
        uint16_t lval = cfg->len_incl ? (uint16_t)(dlen + cfg->len_size) : (uint16_t)dlen;
        if (cfg->len_size == 2U) {
            if (cfg->len_be) {
                buf[pos++] = (uint8_t)(lval >> 8);      /* 大端：高字节先 */
                buf[pos++] = (uint8_t)(lval & 0xFFU);
            } else {
                buf[pos++] = (uint8_t)(lval & 0xFFU);   /* 小端：低字节先 */
                buf[pos++] = (uint8_t)(lval >> 8);
            }
        } else {
            buf[pos++] = (uint8_t)lval;
        }
    }
    if (dlen > 0U && data != NULL) { memcpy(&buf[pos], data, dlen); pos += dlen; }

    append_chk(cfg->chk_type, buf, cfg->chk_from, pos, &buf[pos]);
    pos += chk_size(cfg->chk_type);

    inst->send(buf, pos);
}

/* ================================================================
 * 对外接口
 * ================================================================ */
void proto_reply(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
                 const uint8_t *data, uint8_t dlen)
{
    encode_and_send(inst, inst->cfg->rsp_sof, addr, fc, data, dlen);
}

void proto_reply_error(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
                       uint8_t err_code)
{
    proto_reply(inst, addr, fc, &err_code, 1U);
}

void proto_forward(const proto_inst_t *dst, uint8_t addr, uint8_t fc,
                   const uint8_t *data, uint8_t dlen)
{
    encode_and_send(dst, dst->cfg->req_sof, addr, fc, data, dlen);
}

/* ================================================================
 * 核心：解析并分发接收到的一帧
 * ================================================================ */
void proto_process(proto_inst_t *inst, const uint8_t *buf, uint16_t len)
{
    const ProtoCfg_t *cfg = inst->cfg;
    uint8_t  addr, fc;
    uint16_t dlen, payload_end;
    uint8_t  cs = chk_size(cfg->chk_type);

    /* 自由口：不解析，直接回调 */
    if (inst->fc_table == NULL) {
        if (inst->free_rx_cb) inst->free_rx_cb(buf, len);
        return;
    }

    if (len < (uint16_t)(cfg->data_pos + cs)) return;

    /* 帧头检查 */
    if (cfg->req_sof != 0x00U && buf[0] != cfg->req_sof) return;

    addr = buf[cfg->addr_pos];
    fc   = buf[cfg->fc_pos];

    if (addr != cfg->self_addr) return;

    /* 数据长度 */
    if (cfg->len_pos == 0xFFU) {
        /* 无长度字段（Modbus / 定长帧）：长度由 IDLE 中断给出 */
        dlen = len - cfg->data_pos - cs;
    } else {
        /* 读取 1 或 2 字节长度 */
        if (cfg->len_size == 2U) {
            if (cfg->len_be) {
                dlen = (uint16_t)((uint16_t)buf[cfg->len_pos] << 8 |  /* 大端 */
                                   buf[cfg->len_pos + 1U]);
            } else {
                dlen = (uint16_t)((uint16_t)buf[cfg->len_pos + 1U] << 8 |  /* 小端 */
                                   buf[cfg->len_pos]);
            }
        } else {
            dlen = buf[cfg->len_pos];
        }
        if (cfg->len_incl) {
            if (dlen < cfg->len_size) return;
            dlen -= cfg->len_size;
        }
    }

    if (dlen > cfg->max_data) return;
    payload_end = (uint16_t)(cfg->data_pos + dlen);
    if (len < (uint16_t)(payload_end + cs)) return;

    /* 校验 */
    if (!verify_chk(cfg->chk_type,
                    &buf[cfg->chk_from],
                    (uint16_t)(payload_end - cfg->chk_from),
                    &buf[payload_end])) {
        proto_reply_error(inst, addr, fc, PROTO_ERR_CRC);
        return;
    }

    /* FC 表查找 + 分发 */
    for (uint8_t i = 0U; i < inst->fc_count; i++) {
        if (inst->fc_table[i].fc != fc) continue;
        if (dlen < inst->fc_table[i].min_dlen ||
            dlen > inst->fc_table[i].max_dlen) {
            proto_reply_error(inst, addr, fc, PROTO_ERR_PARAM);
            return;
        }
        inst->fc_table[i].handler(inst, addr, fc, &buf[cfg->data_pos], (uint8_t)dlen);
        return;
    }

    proto_reply_error(inst, addr, fc, PROTO_ERR_FC);
}
