#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "py32f0xx_hal.h"
#include <stdint.h>

/* ================================================================
 * 时间参数（单位 ms，按实际硬件调整）
 * ================================================================ */
#define KEY_FILTER_TIME    10U   /* 消抖时间 */
#define KEY_LONG_TIME      500U  /* 长按判定时间 */
#define KEY_SCAN_PERIOD    5U    /* 扫描周期，需与定时器一致 */

/* ================================================================
 * 按键编号
 * ================================================================ */
#define KEY_NUM_1     0U
#define KEY_NUM_2     1U
#define KEY_NUM_3     2U
#define KEY_NUM_4     3U
#define KEY_TOTAL     4U

/* ================================================================
 * 事件编码：(key_index * 2) + 1 = 短按，(key_index * 2) + 2 = 长按
 * ================================================================ */
#define KEY_EVT_NONE        0U
#define KEY1_SHORT          1U
#define KEY1_LONG           2U
#define KEY2_SHORT          3U
#define KEY2_LONG           4U
#define KEY3_SHORT          5U
#define KEY3_LONG           6U
#define KEY4_SHORT          7U
#define KEY4_LONG           8U

/* ================================================================
 * 事件回调类型
 * key_evt: KEY1_SHORT / KEY1_LONG / ... / KEY4_LONG
 * ================================================================ */
typedef void (*KEY_EventCb_t)(uint8_t key_evt);

/* ================================================================
 * 公共 API
 * ================================================================ */
void BSP_KEY_Init(void);
void KEY_RegisterCallback(KEY_EventCb_t cb);  /* 注册事件回调，可多次注册覆盖 */
void KEY_Process(void);                        /* 扫描 + 事件派发，在定时器中调用 */

/*
 * 返回当前按键位图（消抖后状态）
 * bit0=KEY1  bit1=KEY2  bit2=KEY3  bit3=KEY4
 * 1 = 按下，0 = 释放
 */
uint8_t KEY_GetBitmap(void);

#endif /* __BSP_KEY_H */
