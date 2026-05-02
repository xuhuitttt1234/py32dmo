/*
 * proto_core.h — 二进制通信协议核心定义
 *
 * 【协议帧格式】
 *   字节位置:  0      1      2      3      4…(3+N)   (4+N)  (5+N)
 *   字段含义:  SOF    ADDR   FC     LEN    DATA×N    CRC_L  CRC_H
 *   字节数:    1      1      1      1      0~32      1      1
 *
 *   SOF : 帧头标识，请求帧=0x5A，响应帧=0xA5
 *   ADDR: 设备地址，用于多机总线寻址
 *   FC  : 功能码，标识本帧要执行什么操作
 *   LEN : DATA 区字节数（0~32）
 *   DATA: 参数/返回值，长度由 LEN 决定
 *   CRC : Modbus CRC16，覆盖范围 SOF→DATA
 *
 * 【CRC 覆盖范围说明】
 *   CRC 从 SOF 字节开始计算，覆盖到 DATA 末尾，即 buf[0]~buf[3+N]。
 *   这与标准 Modbus RTU 的起始位置不同，请勿混淆。
 *
 * 【模块职责】
 *   本文件定义协议帧结构、错误码、HAL 抽象接口、FC 描述符表类型。
 *   实现在 proto_core.c（协议引擎）和 proto_handlers.c（业务逻辑）中。
 */

#ifndef __PROTO_CORE_H
#define __PROTO_CORE_H

#include <stdint.h>

/* ================================================================
 * 帧头标识（SOF，Start Of Frame）
 * 接收时用于识别帧方向，发送时由框架自动填充，业务层不需要关心
 * ================================================================ */
#define PROTO_SOF_REQ   0x5AU   /* 主机→MCU，表示"请求" */
#define PROTO_SOF_RSP   0xA5U   /* MCU→主机，表示"响应"或"主动上报" */

/* ================================================================
 * 功能码（FC，Function Code）
 * 每个功能码对应一种操作，handler 表中一一注册
 * ================================================================ */
#define PROTO_FC_PING   0x01U   /* 心跳测试：主机问"在吗"，MCU回"在" */
#define PROTO_FC_PASS   0x02U   /* 透传转发：UART1↔UART2 数据桥接 */
#define PROTO_FC_ADC    0x10U   /* 读取 ADC：返回指定通道的采样值 */
#define PROTO_FC_KEY    0x20U   /* 读取按键：返回当前按下状态；也用于主动上报按键事件 */
#define PROTO_FC_LED    0x30U   /* 控制 LED：查询或设置 LED 显示模式 */

/* ================================================================
 * 错误码（Error Code）
 * CRC 错误或参数非法时，MCU 以 DATA=[错误码] 回复
 * ================================================================ */
#define PROTO_ERR_CRC   0x01U   /* CRC 校验失败，帧可能被干扰或截断 */
#define PROTO_ERR_FC    0x02U   /* 不认识这个功能码 */
#define PROTO_ERR_PARAM 0x03U   /* 参数超出范围（如通道号不存在）*/
#define PROTO_ERR_OFFL  0x04U   /* 目标端口离线（透传时对端不可达）*/

/* ================================================================
 * 数据区最大长度
 * ================================================================ */
#define PROTO_MAX_DATA  32U

/* ================================================================
 * 解码后的帧结构体
 * proto_process 解析成功后填充此结构体，传递给业务 handler
 * ================================================================ */
typedef struct {
    uint8_t sof;                    /* 帧头，REQ=0x5A / RSP=0xA5 */
    uint8_t addr;                   /* 设备地址 */
    uint8_t fc;                     /* 功能码 */
    uint8_t len;                    /* 数据区长度 */
    uint8_t data[PROTO_MAX_DATA];   /* 数据区内容 */
} proto_frame_t;

/* ================================================================
 * 端口描述符（HAL 注入接口）
 *
 * 每个 UART 口对应一个 proto_port_t 实例，包含：
 *   send    — 如何把字节发出去（指向具体 UART 的发送函数）
 *   port_id — 该端口的身份标识，透传时作为"来源标记"写入帧中
 *   peer    — 透传时数据发往的对端端口（互相指向对方）
 *
 * 通过函数指针注入，协议层完全不依赖具体 BSP 函数名。
 * 更换芯片时只需修改 task_proto.c 中的适配函数。
 * ================================================================ */
typedef void (*proto_send_fn)(const uint8_t *buf, uint16_t len);

typedef struct proto_port_s {
    proto_send_fn        send;      /* 发送函数指针，由 task_proto.c 注入 */
    uint8_t              port_id;   /* 端口 ID（0x02=UART1，0x03=UART2）*/
    struct proto_port_s *peer;      /* 透传对端，NULL 表示不支持透传 */
} proto_port_t;

/* ================================================================
 * FC 描述符（FC Descriptor）
 *
 * 每个功能码在此表中注册一行：
 *   fc       — 功能码编号
 *   min_dlen — 请求帧 DATA 区最少字节数（框架层校验，handler 无需重复判断）
 *   max_dlen — 请求帧 DATA 区最多字节数（同上）
 *   handler  — 业务处理函数指针
 *
 * 新增功能码只需在 proto_handlers.c 末尾的 g_fc_table[] 中加一行。
 * ================================================================ */
typedef void (*proto_handler_fn)(const proto_frame_t *req,
                                 const proto_port_t  *port);

typedef struct {
    uint8_t          fc;
    uint8_t          min_dlen;
    uint8_t          max_dlen;
    proto_handler_fn handler;
} fc_desc_t;

/* FC 描述符表由 proto_handlers.c 定义，proto_core.c 查表调用 */
extern const fc_desc_t g_fc_table[];
extern const uint8_t   g_fc_table_len;

/* ================================================================
 * 公共接口
 * ================================================================ */

/*
 * proto_send — 向指定端口发送一个响应帧（RSP，SOF=0xA5）
 *
 * 业务 handler 调用此函数回复主机。
 * 内部自动完成：填充 SOF/ADDR/FC/LEN → 拷贝 DATA → 计算 CRC → 调用 port->send
 */
void proto_send(const proto_port_t *port,
                uint8_t addr, uint8_t fc,
                const uint8_t *data, uint8_t dlen);

/*
 * proto_forward — 向对端口发送一个请求帧（REQ，SOF=0x5A）
 *
 * 透传专用：h_pass 将原始数据包装后通过此函数转发到另一个串口。
 */
void proto_forward(const proto_port_t *dst,
                   uint8_t addr, uint8_t fc,
                   const uint8_t *data, uint8_t dlen);

/*
 * proto_process — 解析并处理一帧数据
 *
 * 由 task_proto.c 的 5ms 定时器调用，处理 DMA+IDLE 接收到的整块数据。
 *
 * 处理流程：
 *   1. 帧长度检查（至少 6 字节）
 *   2. SOF 过滤（只处理 REQ 帧，忽略 RSP 帧）
 *   3. 地址匹配（ADDR ≠ self_addr 则静默丢弃）
 *   4. CRC 校验（失败则回 ERR_CRC）
 *   5. FC 表查找（找不到则回 ERR_FC）
 *   6. dlen 范围校验（超出则回 ERR_PARAM）
 *   7. 调用对应的 handler
 */
void proto_process(const proto_port_t *port,
                   const uint8_t *buf, uint16_t len,
                   uint8_t self_addr);

#endif /* __PROTO_CORE_H */
