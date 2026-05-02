/*
 * task_proto.c — 串口协议任务（OS 调度适配器）
 *
 * 职责：
 *   1. 维护端口注册表，统一轮询各端口的接收状态
 *   2. 初始化各端口、绑定透传对端、启动 5ms 轮询定时器
 *
 * 扩展（新增 UART3）：
 *   uart3_protocol_init();
 *   proto_port_register(&uart3, uart3_protocol_process);
 *   // 按需绑定透传对端
 *   其他代码不需要修改。
 */

#include "mic_os/mic_os.h"
#include "protocol/uart1_protocol.h"
#include "protocol/uart2_protocol.h"
#include "usart/bsp_usart.h"
#include "usart/bsp_uart_tx.h"
#include "tasks/task_proto.h"

#define PROTO_POLL_MS   5U

/* ================================================================
 * 端口注册表
 * ================================================================ */
#define PROTO_MAX_PORTS  4U

typedef struct {
    UART_Handle_t *uart;
    void (*process)(const uint8_t *, uint16_t);
} port_entry_t;

static port_entry_t s_ports[PROTO_MAX_PORTS];
static uint8_t      s_port_cnt = 0U;

static void proto_port_register(UART_Handle_t *uart,
                                 void (*process)(const uint8_t *, uint16_t))
{
    if (s_port_cnt < PROTO_MAX_PORTS) {
        s_ports[s_port_cnt].uart    = uart;
        s_ports[s_port_cnt].process = process;
        s_port_cnt++;
    }
}

static void proto_link_peers(proto_inst_t *a, proto_inst_t *b)
{
    a->peer = b;
    b->peer = a;
}

/* ================================================================
 * 5ms 轮询定时器
 * ================================================================ */
static os_timer_t s_poll_tmr;

static void poll_port(UART_Handle_t *uart,
                      void (*process)(const uint8_t *, uint16_t))
{
    if (!uart->rx_complete) return;

    uint16_t len = uart->rx_len;
    uart->rx_complete = 0U;
    process(uart->rx_buf, len);
}

static void on_poll_timer(void *timer, void *user_data)
{
    uart_tx_poll();
    for (uint8_t i = 0U; i < s_port_cnt; i++) {
        poll_port(s_ports[i].uart, s_ports[i].process);
    }
}

/* ================================================================
 * 初始化
 * ================================================================ */
void task_proto_init(void)
{
    uart_tx_init();

    uart1_protocol_init();
    uart2_protocol_init();

    proto_port_register(&uart1, uart1_protocol_process);
    proto_port_register(&uart2, uart2_protocol_process);

    proto_link_peers(uart1_get_inst(), uart2_get_inst());

    os_timer_create(&s_poll_tmr, on_poll_timer, NULL);
    os_timer_start(&s_poll_tmr, OS_MS_TO_TICK(PROTO_POLL_MS), 1, 0);
}

void task_proto_key_push(uint8_t key_id, uint8_t event)
{
    uart1_key_push(key_id, event);
}
