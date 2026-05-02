#ifndef __PROTO_CODEC_H
#define __PROTO_CODEC_H

#include <stdint.h>

/* ---- SOF ---- */
#define PROTO_SOF_REQ   0x5AU   /* 主机→MCU 请求帧头 */
#define PROTO_SOF_RSP   0xA5U   /* MCU→主机 响应/主动上报帧头 */

/* ---- 功能码 ---- */
#define PROTO_FC_PING   0x01U
#define PROTO_FC_PASS   0x02U
#define PROTO_FC_ADC    0x10U
#define PROTO_FC_KEY    0x20U
#define PROTO_FC_LED    0x30U

/* ---- 错误码 ---- */
#define PROTO_ERR_CRC   0x01U   /* CRC 校验失败 */
#define PROTO_ERR_FC    0x02U   /* 未知功能码 */
#define PROTO_ERR_PARAM 0x03U   /* 参数非法 */
#define PROTO_ERR_OFFL  0x04U   /* 端口离线 */

/* ---- 数据域最大字节数 ---- */
#define PROTO_MAX_DATA  32U

/* ---- 帧结构（解码后） ---- */
typedef struct {
    uint8_t sof;
    uint8_t addr;
    uint8_t fc;
    uint8_t len;
    uint8_t data[PROTO_MAX_DATA];
} proto_frame_t;

/*
 * Modbus CRC16
 * 覆盖范围: SOF → DATA 末尾（含帧头字节）
 */
uint16_t proto_crc16(const uint8_t *data, uint16_t len);

/*
 * 编码帧到 out 缓冲区
 * 返回帧总长度，-1 表示 buf_size 不足
 */
int proto_encode(uint8_t *out, uint8_t buf_size,
                 uint8_t sof, uint8_t addr, uint8_t fc,
                 const uint8_t *data, uint8_t dlen);

/*
 * 解码并校验 CRC
 * 返回  1 = 成功（f 已填充）
 *       0 = CRC 错误（f->addr/fc 仍填充，便于回错误帧）
 *      -1 = 帧过短 / 格式非法
 */
int proto_decode(const uint8_t *in, uint16_t inlen, proto_frame_t *f);

#endif /* __PROTO_CODEC_H */
