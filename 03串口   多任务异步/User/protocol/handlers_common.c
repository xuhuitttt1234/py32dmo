/*
 * handlers_common.c — 通用功能码实现
 *
 * 职责：实现各功能码的业务逻辑。
 * 所有函数只依赖 BSP 接口和 proto_engine，不依赖具体 UART 端口，
 * 可被任意端口的 FC 表引用，也可被端口本地 handler 复用。
 */

#include "protocol/handlers_common.h"
#include "adc/bsp_adc.h"
#include "led/bsp_led.h"
#include "key/bsp_key.h"
#include <string.h>

/* ================================================================
 * 0x01 PING — 在线心跳，回复 0x00
 * ================================================================ */
void fc_ping(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen)
{
    uint8_t ok = 0x00U;
    proto_reply(inst, addr, fc, &ok, 1U);
}

/* ================================================================
 * 0x10 ADC — 读取模拟量
 *
 * 请求：DATA[0] = 通道（0x00=PA2，0x01=PA3，0x02=两路）
 * 响应：每路 3 字节 [通道号, 高8位, 低8位]
 * ================================================================ */
void fc_adc(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
            const uint8_t *data, uint8_t dlen)
{
    uint8_t  ch   = data[0];
    uint8_t  rsp[6];
    uint8_t  rlen = 0U;
    uint8_t  err  = PROTO_ERR_PARAM;
    uint16_t val;

    if (ch == 0x00U || ch == 0x02U) {
        val = ADC_ReadRaw(0U);
        rsp[rlen++] = 0x00U;
        rsp[rlen++] = (uint8_t)(val >> 8);
        rsp[rlen++] = (uint8_t)(val & 0xFFU);
    }
    if (ch == 0x01U || ch == 0x02U) {
        val = ADC_ReadRaw(1U);
        rsp[rlen++] = 0x01U;
        rsp[rlen++] = (uint8_t)(val >> 8);
        rsp[rlen++] = (uint8_t)(val & 0xFFU);
    }

    if (rlen == 0U) {
        proto_reply(inst, addr, fc, &err, 1U);
        return;
    }
    proto_reply(inst, addr, fc, rsp, rlen);
}

/* ================================================================
 * 0x20 KEY — 读取当前按键状态位图
 *
 * 响应：1 字节，bit0=KEY1，…，1=按下，0=释放
 * ================================================================ */
void fc_key(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
            const uint8_t *data, uint8_t dlen)
{
    uint8_t bitmap = KEY_GetBitmap();
    proto_reply(inst, addr, fc, &bitmap, 1U);
}

/* ================================================================
 * 0x30 LED — 查询或设置 LED 模式
 *
 * 请求（查询，dlen=1）：DATA = [led_id]
 * 请求（设置，dlen=2）：DATA = [led_id, mode]
 * 响应：[led_id, 当前模式]
 * ================================================================ */
void fc_led(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
            const uint8_t *data, uint8_t dlen)
{
    uint8_t led_id = data[0];
    uint8_t err    = PROTO_ERR_PARAM;
    uint8_t rsp[2];

    if (led_id >= LED_NUM_MAX) {
        proto_reply(inst, addr, fc, &err, 1U);
        return;
    }

    if (dlen == 1U) {
        rsp[0] = led_id;
        rsp[1] = (uint8_t)LED_GetMode(led_id);
    } else {
        LED_SetMode(led_id, (led_mode_t)data[1]);
        rsp[0] = led_id;
        rsp[1] = data[1];
    }
    proto_reply(inst, addr, fc, rsp, 2U);
}

/* ================================================================
 * 0x02 PASS — 透传转发到对端口
 *
 * 转发帧 DATA[0]=来源端口ID，DATA[1..N]=原始数据。
 * 不向本端口回复，静默转发。
 * ================================================================ */
void fc_pass(const proto_inst_t *inst, uint8_t addr, uint8_t fc,
             const uint8_t *data, uint8_t dlen)
{
    uint8_t fwd[1U + PROTO_MAX_DATA];
    uint8_t err = PROTO_ERR_OFFL;

    if (inst->peer == NULL) {
        proto_reply(inst, addr, fc, &err, 1U);
        return;
    }

    fwd[0] = inst->cfg->port_id;
    if (dlen) memcpy(&fwd[1], data, dlen);
    proto_forward(inst->peer, addr, fc, fwd, (uint8_t)(1U + dlen));
}
