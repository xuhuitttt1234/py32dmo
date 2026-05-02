/*
 * main.c — 系统入口
 *
 * ┌──────────────────────────────────────────────────────────────┐
 * │  应用层（任务）                                               │
 * │  task_heartbeat    task_key         task_proto               │
 * │  LED心跳动画       按键扫描+上报     串口协议收发             │
 * ├──────────────────────────────────────────────────────────────┤
 * │  调度层                                                       │
 * │  mic_os：协作式OS，软件定时器驱动，无抢占无锁无堆栈切换       │
 * ├──────────────────────────────────────────────────────────────┤
 * │  协议层                                                       │
 * │  proto_engine：帧编解码 + FC 表分发（框架，不含业务逻辑）     │
 * │  handlers_common：各功能码业务逻辑（PING/ADC/KEY/LED/PASS）  │
 * │  uart1/2_protocol：端口配置（FC注册表 + 发送适配）           │
 * ├──────────────────────────────────────────────────────────────┤
 * │  硬件抽象层（BSP）                                            │
 * │  bsp_usart（DMA+IDLE）  bsp_led  bsp_key  bsp_adc           │
 * └──────────────────────────────────────────────────────────────┘
 *
 * 串口说明：
 *   UART1（PF1/PF0）：主控口，连接上位机，按键事件从此上报
 *   UART2（PA0/PA1）：扩展口，透传或外设，支持与 UART1 互转发
 *   两路均采用 DMA + IDLE 中断接收，CPU 接收时无需等待
 *
 * 任务说明：
 *   task_heartbeat：50ms 定时器，驱动所有 LED 显示动画
 *   task_key      ：5ms 定时器，扫描按键，事件经协议帧上报 UART1
 *   task_proto    ：5ms 定时器，轮询两路串口，收到完整帧后分发处理
 */

#include "Sysrun/Sysrun.h"
#include "tasks/task_heartbeat.h"
#include "tasks/task_key.h"
#include "tasks/task_proto.h"

int main(void)
{
    Sys_Init();               /* 硬件初始化（时钟、GPIO、UART、ADC 等）*/
    os_init();                /* OS 初始化（定时器链表、任务队列）*/

    task_heartbeat_init();    /* LED 心跳动画，50ms 节拍 */
    task_key_init();          /* 按键扫描，5ms 周期 */
    task_proto_init();        /* 串口协议，注册两路端口，5ms 轮询 */

    while (1) {
        os_run();             /* 检查并执行所有到期的定时器回调 */
    }
}
