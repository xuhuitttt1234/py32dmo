#include "mic_os/mic_os.h"
#include "key/bsp_key.h"
#include "usart/bsp_usart.h"
#include "shared_data/shared_data.h"
#include <stdio.h>
#include <string.h>

/* ================================================================
 * 串口打印当前两个共享变量
 * ================================================================ */
static char s_print_buf[48];

static void print_vals(void)
{
    int len = snprintf(s_print_buf, sizeof(s_print_buf),
                       "[KEY] val1=%d  val2=%d\r\n",
                       (int)g_val1, (int)g_val2);
    UART_Send_Data(&uart1, (uint8_t *)s_print_buf, (uint16_t)len);
}

/* ================================================================
 * 各按键事件处理：更新共享变量后打印
 * ================================================================ */
static void on_key1_short(void) { g_val1 += 1;   print_vals(); }
static void on_key1_long(void)  { g_val1 += 10;  print_vals(); }
static void on_key2_short(void) { g_val1 -= 1;   print_vals(); }
static void on_key2_long(void)  { g_val1 -= 10;  print_vals(); }
static void on_key3_short(void) { g_val2 += 1;   print_vals(); }
static void on_key3_long(void)  { g_val2 += 10;  print_vals(); }
static void on_key4_short(void) { g_val2 -= 1;   print_vals(); }
static void on_key4_long(void)  { g_val2 -= 10;  print_vals(); }

/* ================================================================
 * 事件派发表：事件编码 → 处理函数（新增按键只需加一行）
 * ================================================================ */
typedef void (*key_handler_t)(void);

static const key_handler_t s_handler[] = {
    NULL,           /* KEY_EVT_NONE */
    on_key1_short,  /* KEY1_SHORT   */
    on_key1_long,   /* KEY1_LONG    */
    on_key2_short,  /* KEY2_SHORT   */
    on_key2_long,   /* KEY2_LONG    */
    on_key3_short,  /* KEY3_SHORT   */
    on_key3_long,   /* KEY3_LONG    */
    on_key4_short,  /* KEY4_SHORT   */
    on_key4_long,   /* KEY4_LONG    */
};

static void on_key_event(uint8_t key_evt)
{
    if (key_evt >= sizeof(s_handler) / sizeof(s_handler[0])) return;
    if (s_handler[key_evt] != NULL) {
        s_handler[key_evt]();
    }
}

/* ================================================================
 * 定时器：每 KEY_SCAN_PERIOD ms 驱动按键扫描
 * ================================================================ */
static os_timer_t s_timer;

static void on_scan_timer(void *t, void *ptr)
{
    KEY_Process();
}

/* ================================================================
 * 模块初始化
 * ================================================================ */
void task_key_init(void)
{
    KEY_RegisterCallback(on_key_event);
    os_timer_create(&s_timer, on_scan_timer, NULL);
    os_timer_start(&s_timer, OS_MS_TO_TICK(KEY_SCAN_PERIOD), 1, 0);
}
