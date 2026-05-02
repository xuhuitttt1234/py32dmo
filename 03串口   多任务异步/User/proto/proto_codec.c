#include "proto/proto_codec.h"
#include <string.h>

/* Modbus CRC16 半字节查表 */
static const uint16_t s_crc_tab[16] = {
    0x0000U, 0xCC01U, 0xD801U, 0x1400U,
    0xF001U, 0x3C00U, 0x2800U, 0xE401U,
    0xA001U, 0x6C00U, 0x7800U, 0xB401U,
    0x5000U, 0x9C01U, 0x8801U, 0x4400U,
};

uint16_t proto_crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFU;
    while (len--) {
        uint8_t ch = *data++;
        crc = s_crc_tab[(ch ^ crc) & 0x0FU] ^ (crc >> 4);
        crc = s_crc_tab[((ch >> 4) ^ crc) & 0x0FU] ^ (crc >> 4);
    }
    return crc;
}

int proto_encode(uint8_t *out, uint8_t buf_size,
                 uint8_t sof, uint8_t addr, uint8_t fc,
                 const uint8_t *data, uint8_t dlen)
{
    uint8_t total = 6U + dlen;   /* SOF ADDR FC LEN [DATA×dlen] CRC_L CRC_H */
    if (total > buf_size) return -1;

    out[0] = sof;
    out[1] = addr;
    out[2] = fc;
    out[3] = dlen;
    if (dlen && data) memcpy(&out[4], data, dlen);

    uint16_t crc = proto_crc16(&out[0], (uint16_t)(4U + dlen)); /* SOF→DATA */
    out[4U + dlen] = (uint8_t)(crc & 0xFFU);
    out[5U + dlen] = (uint8_t)(crc >> 8);

    return (int)total;
}

int proto_decode(const uint8_t *in, uint16_t inlen, proto_frame_t *f)
{
    if (inlen < 6U) return -1;

    uint8_t dlen = in[3];
    if (dlen > PROTO_MAX_DATA) return -1;
    if (inlen < (uint16_t)(6U + dlen)) return -1;

    /* 至少把 addr/fc 填上，供 CRC 错误时回帧用 */
    f->sof  = in[0];
    f->addr = in[1];
    f->fc   = in[2];
    f->len  = dlen;

    uint16_t crc_recv = (uint16_t)in[4U + dlen] | ((uint16_t)in[5U + dlen] << 8);
    uint16_t crc_calc = proto_crc16(&in[0], (uint16_t)(4U + dlen)); /* SOF→DATA */
    if (crc_recv != crc_calc) return 0;  /* CRC mismatch */

    if (dlen) memcpy(f->data, &in[4], dlen);
    return 1;
}
