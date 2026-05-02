#include "bsp_usart.h"
#include <string.h>

// ===================== 全局定义 =====================
#if USE_USART1
uint8_t uart1_rx_buf[USART1_DMA_BUF_SIZE] = {0};
UART_Handle_t uart1 = {
    .rx_buf = uart1_rx_buf,
    .buf_size = USART1_DMA_BUF_SIZE,
    .rx_len = 0,
    .rx_complete = 0,
};
#endif

#if USE_USART2
uint8_t uart2_rx_buf[USART2_DMA_BUF_SIZE] = {0};
UART_Handle_t uart2 = {
    .rx_buf = uart2_rx_buf,
    .buf_size = USART2_DMA_BUF_SIZE,
    .rx_len = 0,
    .rx_complete = 0,
};
#endif

// ===================== DMA 通道映射函数 =====================
static uint32_t getDmaUartConfig(USART_TypeDef* usart, DMA_Channel_TypeDef* ch)
{
    uint32_t cfg = 0;
    if(usart == USART1) cfg = 0x06;
    else if(usart == USART2) cfg = 0x08;
    else return 0;

    if(ch == DMA1_Channel1) return cfg << 0;
    if(ch == DMA1_Channel2) return cfg << 8;
    if(ch == DMA1_Channel3) return cfg << 16;
    return 0;
}

// ===================== 单路串口初始化 =====================
static void UART_Init(UART_Handle_t *uart, USART_TypeDef *Instance, uint32_t baud,
                      GPIO_TypeDef *gpioPort, uint32_t txPin, uint32_t rxPin, uint32_t af)
{
    GPIO_InitTypeDef gpio = {0};

    // 时钟使能
    if(Instance == USART1) {
        __HAL_RCC_USART1_CLK_ENABLE();
        __HAL_RCC_GPIOF_CLK_ENABLE();
    } else if(Instance == USART2) {
        __HAL_RCC_USART2_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
    }
    __HAL_RCC_DMA_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    // TX 引脚配置
    gpio.Pin = txPin;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = af;
    HAL_GPIO_Init(gpioPort, &gpio);

    // RX 引脚配置
    gpio.Pin = rxPin;
    gpio.Mode = GPIO_MODE_AF_PP;
    HAL_GPIO_Init(gpioPort, &gpio);

    // DMA 通道映射
    uint32_t dmaCfg = getDmaUartConfig(Instance, uart->hdma_rx.Instance);
    HAL_SYSCFG_DMA_Req(dmaCfg);

    // DMA 配置
    uart->hdma_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    uart->hdma_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    uart->hdma_rx.Init.MemInc = DMA_MINC_ENABLE;
    uart->hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    uart->hdma_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    uart->hdma_rx.Init.Mode = DMA_CIRCULAR;
    uart->hdma_rx.Init.Priority = DMA_PRIORITY_LOW;
    if(HAL_DMA_Init(&uart->hdma_rx) != HAL_OK) Error_Handler();

    __HAL_LINKDMA(&uart->huart, hdmarx, uart->hdma_rx);

    // UART 配置
    uart->huart.Instance = Instance;
    uart->huart.Init.BaudRate = baud;
    uart->huart.Init.WordLength = UART_WORDLENGTH_8B;
    uart->huart.Init.StopBits = UART_STOPBITS_1;
    uart->huart.Init.Parity = UART_PARITY_NONE;
    uart->huart.Init.Mode = UART_MODE_TX_RX;
    uart->huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    uart->huart.Init.OverSampling = UART_OVERSAMPLING_16;
    if(HAL_UART_Init(&uart->huart) != HAL_OK) Error_Handler();

    // 中断配置
    if(Instance == USART1) {
        HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(USART1_IRQn);
    } else if(Instance == USART2) {
        HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(USART2_IRQn);
    }

    __HAL_UART_ENABLE_IT(&uart->huart, UART_IT_IDLE);
    HAL_UART_Receive_DMA(&uart->huart, uart->rx_buf, uart->buf_size);
}

// ===================== 统一初始化 =====================
void BSP_USART_Init(void)
{
#if USE_USART1
    uart1.hdma_rx.Instance = USART1_DMA_INSTANCE;
    UART_Init(&uart1, USART1, USART1_BAUDRATE,
              USART1_GPIO_PORT, USART1_TX_PIN, USART1_RX_PIN, USART1_GPIO_AF);
#endif

#if USE_USART2
    uart2.hdma_rx.Instance = USART2_DMA_INSTANCE;
    UART_Init(&uart2, USART2, USART2_BAUDRATE,
              USART2_GPIO_PORT, USART2_TX_PIN, USART2_RX_PIN, USART2_GPIO_AF);
#endif
}

// ===================== 发送 =====================
void UART_Send_Data(UART_Handle_t *uart, uint8_t *data, uint16_t len)
{
    if(data && len) HAL_UART_Transmit(&uart->huart, data, len, 1000);
}

// ===================== 中断服务函数 =====================
#if USE_USART1
void USART1_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&uart1.huart, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&uart1.huart);
        HAL_UART_DMAStop(&uart1.huart);
        uart1.rx_len      = uart1.buf_size - __HAL_DMA_GET_COUNTER(&uart1.hdma_rx);
        uart1.rx_complete = 1;
        /* 立即重启 DMA，保证下一帧能正常接收 */
        HAL_UART_Receive_DMA(&uart1.huart, uart1.rx_buf, uart1.buf_size);
    }
    HAL_UART_IRQHandler(&uart1.huart);
}
#endif

#if USE_USART2
void USART2_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&uart2.huart, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&uart2.huart);
        HAL_UART_DMAStop(&uart2.huart);
        uart2.rx_len      = uart2.buf_size - __HAL_DMA_GET_COUNTER(&uart2.hdma_rx);
        uart2.rx_complete = 1;
        /* 立即重启 DMA，保证下一帧能正常接收 */
        HAL_UART_Receive_DMA(&uart2.huart, uart2.rx_buf, uart2.buf_size);
    }
    HAL_UART_IRQHandler(&uart2.huart);
}
#endif

/* ===================== 接收处理 =====================
 * 收到一帧数据后重启 DMA 接收。
 * 上层处理：直接访问 uart1.rx_buf / uart1.rx_len / uart1.rx_complete。
 * ===================================================== */
void UART_Task(void)
{
#if USE_USART1
    if (uart1.rx_complete) {
        /* 在此处理 uart1.rx_buf[0..uart1.rx_len-1] */
        uart1.rx_complete = 0;
        HAL_UART_Receive_DMA(&uart1.huart, uart1.rx_buf, uart1.buf_size);
    }
#endif

#if USE_USART2
    if (uart2.rx_complete) {
        /* 在此处理 uart2.rx_buf[0..uart2.rx_len-1] */
        uart2.rx_complete = 0;
        HAL_UART_Receive_DMA(&uart2.huart, uart2.rx_buf, uart2.buf_size);
    }
#endif
}

// ===================== 错误处理 =====================
//void Error_Handler(void)
//{
//    while(1) HAL_Delay(500);
//}
