#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "py32f0xx_hal.h"

// ===================== 模块选择 =====================
#define USE_USART1             1       // 1=使用, 0=不使用
#define USE_USART2             1       // 1=使用, 0=不使用

// ===================== 串口1 配置 =====================
#if USE_USART1
#define USART1_BAUDRATE        19200U
#define USART1_TX_TIMEOUT      1000U
#define USART1_DMA_BUF_SIZE    50U

#define USART1_GPIO_PORT       GPIOF
#define USART1_TX_PIN          GPIO_PIN_1
#define USART1_RX_PIN          GPIO_PIN_0
#define USART1_GPIO_AF         GPIO_AF8_USART1

#define USART1_DMA_INSTANCE    DMA1_Channel1
#endif

// ===================== 串口2 配置 =====================
#if USE_USART2
#define USART2_BAUDRATE        9600U
#define USART2_TX_TIMEOUT      1000U
#define USART2_DMA_BUF_SIZE    30U

#define USART2_GPIO_PORT       GPIOA
#define USART2_TX_PIN          GPIO_PIN_0
#define USART2_RX_PIN          GPIO_PIN_1
#define USART2_GPIO_AF         GPIO_AF9_USART2

#define USART2_DMA_INSTANCE    DMA1_Channel2
#endif

// ===================== 结构体 =====================
typedef struct {
    UART_HandleTypeDef huart;
    DMA_HandleTypeDef hdma_rx;
    uint8_t *rx_buf;
    volatile uint16_t rx_len;
    volatile uint8_t rx_complete;
    uint16_t buf_size;
} UART_Handle_t;

// ===================== 外部变量 =====================
#if USE_USART1
extern UART_Handle_t uart1;
#endif

#if USE_USART2
extern UART_Handle_t uart2;
#endif

// ===================== 接口函数 =====================
void BSP_USART_Init(void);
void UART_Send_Data(UART_Handle_t *uart, uint8_t *data, uint16_t len);
void UART_Task(void);
void Error_Handler(void);


#endif
