/*
 * protocol_config.h — 协议帧格式描述（ProtoCfg_t）
 *
 * 核心思想：用一张配置表描述任意二进制帧格式，
 * 引擎根据配置自动完成解析，无需修改引擎代码。
 *
 * ┌─────────────────────────────────────────────────────────────────┐
 * │  填写示例                                                        │
 * │                                                                  │
 * │  自定义帧（1字节长度）：                                              │
 * │    [0x5A][ADDR][FC][LEN][DATA...][CRC_L][CRC_H]                      │
 * │    .len_pos=3  .len_size=1  .len_be=0（忽略）  .data_pos=4           │
 * │                                                                        │
 * │  自定义帧（2字节长度，大端）：                                        │
 * │    [0xAA][ADDR][FC][LEN_H][LEN_L][DATA...][CRC_L][CRC_H]             │
 * │    .len_pos=3  .len_size=2  .len_be=1  .data_pos=5                    │
 * │                                                                        │
 * │  自定义帧（2字节长度，小端）：                                        │
 * │    [0xAA][ADDR][FC][LEN_L][LEN_H][DATA...][CRC_L][CRC_H]             │
 * │    .len_pos=3  .len_size=2  .len_be=0  .data_pos=5                    │
 * │                                                                        │
 * │  Modbus RTU：[ADDR][FC][DATA...][CRC_L][CRC_H]                       │
 * │    .req_sof=0  .addr_pos=0  .fc_pos=1  .len_pos=0xFF  .data_pos=2    │
 * │    .chk_type=CHK_CRC16  .chk_from=0                                   │
 * └─────────────────────────────────────────────────────────────────┘
 */

#ifndef __PROTOCOL_CONFIG_H
#define __PROTOCOL_CONFIG_H

#include <stdint.h>

/* ================================================================
 * 校验算法
 * ================================================================ */
typedef enum {
    CHK_NONE  = 0,   /* 无校验（调试用）*/
    CHK_CRC16 = 1,   /* CRC16 Modbus，2字节，LSB先 */
    CHK_CRC8  = 2,   /* CRC8 SMBUS，1字节 */
    CHK_XOR   = 3,   /* 异或，1字节 */
    CHK_SUM   = 4,   /* 累加和低字节，1字节 */
} chk_type_t;

/* ================================================================
 * 帧格式描述表
 *
 * 所有偏移量均从 buf[0]（帧首字节）起算。
 *
 * len_pos = 0xFF：表示帧无独立长度字段，数据长度由 IDLE 中断决定。
 *           适用于 Modbus RTU、定长帧等。
 *
 * chk_from：校验计算起始偏移，通常为 0（从帧头/地址开始覆盖）。
 * ================================================================ */
typedef struct {
    /* 帧头 */
    uint8_t    req_sof;      /* 请求帧头字节（0x00=无帧头，如 Modbus）*/
    uint8_t    rsp_sof;      /* 响应帧头字节（0x00=无帧头）*/

    /* 字段偏移 */
    uint8_t    addr_pos;     /* 地址字节偏移 */
    uint8_t    fc_pos;       /* 功能码字节偏移 */
    uint8_t    len_pos;      /* 长度字段偏移（0xFF=无长度字段）*/
    uint8_t    len_size;     /* 长度字段字节数（1 或 2；len_pos=0xFF 时忽略）*/
    uint8_t    len_be;       /* 字节序（1=大端高字节先，0=小端低字节先；len_size=1 时忽略）*/
    uint8_t    len_incl;     /* 长度是否包含自身字节数（1=是，0=否）*/
    uint8_t    data_pos;     /* 数据区起始偏移 */

    /* 校验 */
    chk_type_t chk_type;    /* 校验算法 */
    uint8_t    chk_from;     /* 校验计算起始偏移（通常=0）*/

    /* 端口参数 */
    uint8_t    self_addr;    /* 本机地址（地址不匹配时静默丢弃）*/
    uint8_t    port_id;      /* 端口标识（透传时作来源标记）*/
    uint16_t   max_data;     /* 数据区最大字节数 */
} ProtoCfg_t;

/* ================================================================
 * 通用错误码（由引擎或 handler 回复给对端）
 * ================================================================ */
#define PROTO_ERR_CRC    0x01U   /* 校验失败 */
#define PROTO_ERR_FC     0x02U   /* 未知功能码 */
#define PROTO_ERR_PARAM  0x03U   /* 参数非法 */
#define PROTO_ERR_OFFL   0x04U   /* 对端离线 */

/* 数据区最大字节数上限（影响帧缓冲区大小）*/
#define PROTO_MAX_DATA   64U

#endif /* __PROTOCOL_CONFIG_H */
