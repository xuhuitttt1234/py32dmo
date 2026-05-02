/*
 * bsp_uart_tx.c — UART 非阻塞发送队列（中断方式）
 *
 * 【为什么用 IT 而不用 DMA TX】
 *
 *   PY32F030 只有 3 个 DMA 通道：
 *     Channel1 → UART1 RX（IDLE+DMA 接收）
 *     Channel2 → UART2 RX
 *     Channel3 → 只剩这一个，两路 UART TX 都要共用，
 *                还需要在每帧发送前通过 SYSCFG->CFGR1 切换映射，
 *                无 DMA 中断时还要轮询 TC 标志。
 *
 *   在 9600 bps 下发一帧 10 字节只需 10ms，IT 中断（每字节一次）
 *   总开销 < 10µs，DMA 的优势在此场景下为零，复杂度却高出很多。
 *
 * 【工作原理】
 *
 *   调用 uart_tx_send：
 *     - 若通道空闲：数据复制到 active_buf，立即调用 HAL_UART_Transmit_IT
 *     - 若通道忙：数据复制到 pending_buf 排队等待（1 帧缓冲）
 *
 *   HAL_UART_TxCpltCallback（UART TX 完成中断回调）：
 *     - 通道标为空闲
 *     - 若 pending 有数据，立即移入 active_buf 并发出
 *
 *   两路串口各自独立，互不干扰。
 */

#include "usart/bsp_uart_tx.h"
#include "usart/bsp_usart.h"
#include <string.h>

/* ================================================================
 * 单路串口的发送状态
 * ================================================================ */
typedef struct {
    uint8_t  active_buf[UART_TX_SLOT_SIZE];  /* IT 正在发的帧（HAL 直接读此内存）*/
    uint16_t active_len;
    uint8_t  active_busy;                    /* 1=IT 正在发送 */

    uint8_t  pending_buf[UART_TX_SLOT_SIZE]; /* 下一帧等待队列 */
    uint16_t pending_len;
    uint8_t  pending_valid;                  /* 1=有待发数据 */

    UART_HandleTypeDef *huart;
} uart_tx_ch_t;

static uart_tx_ch_t s_ch1;   /* UART1 */
static uart_tx_ch_t s_ch2;   /* UART2 */

/* ================================================================
 * 内部：启动 IT 发送
 * ================================================================ */
static void launch_tx(uart_tx_ch_t *ch)
{
    ch->active_busy = 1U;
    HAL_UART_Transmit_IT(ch->huart, ch->active_buf, ch->active_len);
}

/* ================================================================
 * HAL TX 完成回调（在 UART TC 中断中调用，ISR 上下文）
 *
 * HAL 在回调前已将 gState 置为 READY，因此在此再次调用
 * HAL_UART_Transmit_IT 是安全的。
 * ================================================================ */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    uart_tx_ch_t *ch = (huart->Instance == USART1) ? &s_ch1 : &s_ch2;

    ch->active_busy = 0U;

    if (ch->pending_valid) {
        memcpy(ch->active_buf, ch->pending_buf, ch->pending_len);
        ch->active_len    = ch->pending_len;
        ch->pending_valid = 0U;
        launch_tx(ch);
    }
}

/* ================================================================
 * 初始化（在 BSP_USART_Init 之后调用一次）
 * ================================================================ */
void uart_tx_init(void)
{
    memset(&s_ch1, 0, sizeof(s_ch1));
    memset(&s_ch2, 0, sizeof(s_ch2));
    s_ch1.huart = &uart1.huart;
    s_ch2.huart = &uart2.huart;
}

/* ================================================================
 * 轮询（保留接口，IT 模式下由中断回调驱动，本函数为空）
 * ================================================================ */
void uart_tx_poll(void)
{
    /* IT 模式：TX 完成由 HAL_UART_TxCpltCallback 驱动，无需主动轮询 */
}

/* ================================================================
 * 非阻塞发送接口
 * ================================================================ */
void uart_tx_send(UART_HandleTypeDef *huart,
                  const uint8_t *buf, uint16_t len)
{
    uart_tx_ch_t *ch;

    if (!buf || len == 0U || len > UART_TX_SLOT_SIZE) return;

    ch = (huart->Instance == USART1) ? &s_ch1 : &s_ch2;

    if (!ch->active_busy) {
        memcpy(ch->active_buf, buf, len);
        ch->active_len = len;
        launch_tx(ch);
    } else if (!ch->pending_valid) {
        memcpy(ch->pending_buf, buf, len);
        ch->pending_len   = len;
        ch->pending_valid = 1U;
    }
    /* 两槽都满：丢弃（正常协议频率下不会发生）*/
}
