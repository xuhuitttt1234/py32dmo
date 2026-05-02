/*
 * proto_handlers.c — 各功能码的业务处理逻辑
 *
 * 【职责】
 *   实现每个功能码（FC）对应的具体操作：
 *   读 ADC、控制 LED、查询按键、透传转发、心跳回复。
 *
 * 【如何新增功能码】
 *   1. 在 proto_core.h 中定义新的 FC 宏（如 #define PROTO_FC_XXX 0x40U）
 *   2. 在本文件末尾写 handler 函数：static void h_xxx(...)
 *   3. 在末尾的 g_fc_table[] 中加一行 { PROTO_FC_XXX, min, max, h_xxx }
 *   其他文件不需要修改。
 *
 * 【handler 函数规则】
 *   - 入参：已解码的帧（req）+ 当前端口描述符（port）
 *   - 框架已完成 dlen 范围校验，handler 内只做业务判断
 *   - 用 proto_send 回复，用 proto_forward 转发
 *   - 禁止在 handler 中阻塞等待（会卡死调度器）
 */

#include "proto/proto_core.h"
#include "adc/bsp_adc.h"
#include "led/bsp_led.h"
#include "key/bsp_key.h"
#include <string.h>

/* ================================================================
 * FC=0x01  PING — 心跳测试
 *
 * 主机发送此命令确认 MCU 在线。
 * 请求：DATA 为空（dlen=0）
 * 响应：DATA = [0x00]，表示"正常在线"
 * ================================================================ */
static void h_ping(const proto_frame_t *req, const proto_port_t *port)
{
    uint8_t ok = 0x00U;
    proto_send(port, req->addr, PROTO_FC_PING, &ok, 1U);
}

/* ================================================================
 * FC=0x10  ADC — 读取模拟量采样值
 *
 * 请求：DATA[0] = 通道号
 *   0x00 → PA2（ADC 通道 2）
 *   0x01 → PA3（ADC 通道 3）
 *   0x02 → PA2 和 PA3 两路一起返回
 *
 * 响应：每路返回 3 字节：[通道号, 高8位, 低8位]
 *   例如单路 PA2 值为 2048 时：DATA = [0x00, 0x08, 0x00]
 *   两路同时：DATA = [0x00, xx, xx, 0x01, xx, xx]，共 6 字节
 * ================================================================ */
static void h_adc(const proto_frame_t *req, const proto_port_t *port)
{
    uint8_t  ch   = req->data[0];   /* 请求的通道号 */
    uint8_t  rsp[6];                /* 最多返回 2 路 × 3 字节 */
    uint8_t  rlen = 0U;
    uint8_t  err  = PROTO_ERR_PARAM;
    uint16_t val;

    if (ch == 0x00U || ch == 0x02U) {   /* 读 PA2 */
        val = ADC_ReadRaw(0U);
        rsp[rlen++] = 0x00U;
        rsp[rlen++] = (uint8_t)(val >> 8);
        rsp[rlen++] = (uint8_t)(val & 0xFFU);
    }
    if (ch == 0x01U || ch == 0x02U) {   /* 读 PA3 */
        val = ADC_ReadRaw(1U);
        rsp[rlen++] = 0x01U;
        rsp[rlen++] = (uint8_t)(val >> 8);
        rsp[rlen++] = (uint8_t)(val & 0xFFU);
    }

    if (rlen == 0U) {
        /* ch 不在 0x00~0x02 范围内 */
        proto_send(port, req->addr, PROTO_FC_ADC, &err, 1U);
        return;
    }
    proto_send(port, req->addr, PROTO_FC_ADC, rsp, rlen);
}

/* ================================================================
 * FC=0x20  KEY — 读取当前按键状态（位图）
 *
 * 请求：DATA 为空（dlen=0）
 * 响应：DATA = [bitmap]，1 字节
 *   bit0 = KEY1 状态，bit1 = KEY2 状态，…，1=按下，0=未按
 *   例：同时按下 KEY1 和 KEY3 时返回 0x05（0b00000101）
 *
 * 注意：此功能码还用于 MCU→主机 主动上报按键事件（task_proto_key_push）
 * ================================================================ */
static void h_key(const proto_frame_t *req, const proto_port_t *port)
{
    uint8_t bitmap = KEY_GetBitmap();
    proto_send(port, req->addr, PROTO_FC_KEY, &bitmap, 1U);
}

/* ================================================================
 * FC=0x30  LED — 查询或设置 LED 显示模式
 *
 * 请求（查询）：DATA = [led_id]，dlen=1
 * 请求（设置）：DATA = [led_id, mode]，dlen=2
 * 响应：DATA = [led_id, 当前模式]，dlen=2
 *
 * LED 模式枚举（见 bsp_led.h）：
 *   0x00=熄灭  0x01=常亮  0x02=慢闪1Hz  0x03=快闪5Hz  0x04=心跳
 * ================================================================ */
static void h_led(const proto_frame_t *req, const proto_port_t *port)
{
    uint8_t led_id = req->data[0];
    uint8_t err    = PROTO_ERR_PARAM;
    uint8_t rsp[2];

    if (led_id >= LED_NUM_MAX) {
        proto_send(port, req->addr, PROTO_FC_LED, &err, 1U);
        return;
    }

    if (req->len == 1U) {
        /* 查询：返回 [id, 当前模式] */
        rsp[0] = led_id;
        rsp[1] = (uint8_t)LED_GetMode(led_id);
    } else {
        /* 设置：应用新模式，返回 [id, 新模式] 确认 */
        LED_SetMode(led_id, (led_mode_t)req->data[1]);
        rsp[0] = led_id;
        rsp[1] = req->data[1];
    }
    proto_send(port, req->addr, PROTO_FC_LED, rsp, 2U);
}

/* ================================================================
 * FC=0x02  PASS — 透明转发（串口桥接）
 *
 * 将来自某个串口的数据原样转发到另一个串口，
 * 同时在转发帧中标记来源（port_id），接收方可以知道数据从哪里来。
 *
 * 转发方向（自动判断，无需主机指定）：
 *   串口1 收到 → 转发到串口2（不回复串口1）
 *   串口2 收到 → 转发到串口1（不回复串口2）
 *
 * 转发帧格式（DATA 区）：
 *   DATA[0]     = 来源端口 ID（0x02=UART1，0x03=UART2）
 *   DATA[1..N]  = 原始数据
 * ================================================================ */
static void h_pass(const proto_frame_t *req, const proto_port_t *port)
{
    uint8_t fwd[1U + PROTO_MAX_DATA];  /* 转发数据：[来源ID + 原始数据] */
    uint8_t err = PROTO_ERR_OFFL;

    if (port->peer == NULL) {
        /* 对端口未配置（单口模式或硬件未接），报告离线 */
        proto_send(port, req->addr, PROTO_FC_PASS, &err, 1U);
        return;
    }

    /* 打包：在原始数据头部插入来源端口 ID */
    fwd[0] = port->port_id;
    if (req->len) memcpy(&fwd[1], req->data, req->len);

    /* 静默转发到对端口，不向来源端口回复 */
    proto_forward(port->peer, req->addr, PROTO_FC_PASS,
                  fwd, (uint8_t)(1U + req->len));
}

/* ================================================================
 * FC 描述符表（g_fc_table）
 *
 * proto_core.c 收到帧后在此表中查找对应 handler。
 * 表中顺序不影响功能，建议按 FC 编号排列便于查阅。
 *
 * 列说明：
 *   功能码    DATA最少字节  DATA最多字节  处理函数
 * ================================================================ */
const fc_desc_t g_fc_table[] = {
    { PROTO_FC_PING, 0U,  0U,             h_ping },
    { PROTO_FC_PASS, 0U,  PROTO_MAX_DATA, h_pass },
    { PROTO_FC_ADC,  1U,  1U,             h_adc  },
    { PROTO_FC_KEY,  0U,  0U,             h_key  },
    { PROTO_FC_LED,  1U,  2U,             h_led  },
};

const uint8_t g_fc_table_len =
    (uint8_t)(sizeof(g_fc_table) / sizeof(g_fc_table[0]));
