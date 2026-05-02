#include "key/bsp_key.h"

/* ================================================================
 * 私有类型
 * ================================================================ */
#define KEY_IDLE    0U
#define KEY_PRESS   1U
#define KEY_NULL    0U
#define KEY_SHORT   1U
#define KEY_LONG    2U

#define FILT_CNT_MAX  (KEY_FILTER_TIME / KEY_SCAN_PERIOD)
#define LONG_CNT_MAX  (KEY_LONG_TIME   / KEY_SCAN_PERIOD)

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    uint8_t       status;
    uint8_t       event;
    uint8_t       filter_cnt;
    uint16_t      press_cnt;
    uint8_t       long_flag;
} Key_Dev_t;

/* ================================================================
 * 私有数据（仅本文件可见）
 * ================================================================ */
static Key_Dev_t s_keys[KEY_TOTAL] = {
    {GPIOA, GPIO_PIN_15, KEY_IDLE, KEY_NULL, 0, 0, 0},  /* KEY1: PA15 */
    {GPIOB, GPIO_PIN_3,  KEY_IDLE, KEY_NULL, 0, 0, 0},  /* KEY2: PB3  */
    {GPIOB, GPIO_PIN_4,  KEY_IDLE, KEY_NULL, 0, 0, 0},  /* KEY3: PB4  */
    {GPIOB, GPIO_PIN_5,  KEY_IDLE, KEY_NULL, 0, 0, 0},  /* KEY4: PB5  */
};

/* 事件编码表：[key_index][event_type(SHORT=0, LONG=1)] → key_evt */
static const uint8_t s_evt_code[KEY_TOTAL][2] = {
    {KEY1_SHORT, KEY1_LONG},
    {KEY2_SHORT, KEY2_LONG},
    {KEY3_SHORT, KEY3_LONG},
    {KEY4_SHORT, KEY4_LONG},
};

static KEY_EventCb_t s_event_cb = NULL;

/* ================================================================
 * 私有函数
 * ================================================================ */
static uint8_t read_pin(const Key_Dev_t *k)
{
    /* 低电平有效：引脚为低 → 返回 KEY_PRESS */
    return (HAL_GPIO_ReadPin(k->port, k->pin) == GPIO_PIN_RESET) ? KEY_PRESS : KEY_IDLE;
}

static void scan(void)
{
    for (uint8_t i = 0; i < KEY_TOTAL; i++) {
        Key_Dev_t *k = &s_keys[i];
        uint8_t curr = read_pin(k);

        /* 消抖 */
        if (curr != k->status) {
            if (++k->filter_cnt >= FILT_CNT_MAX) {
                k->status     = curr;
                k->filter_cnt = 0;
            }
        } else {
            k->filter_cnt = 0;
        }

        /* 状态机 */
        if (k->status == KEY_PRESS) {
            if (++k->press_cnt >= LONG_CNT_MAX && k->long_flag == 0U) {
                k->event     = KEY_LONG;
                k->long_flag = 1U;
            }
        } else {
            if (k->press_cnt > 0U && k->long_flag == 0U) {
                k->event = KEY_SHORT;
            }
            k->press_cnt = 0U;
            k->long_flag = 0U;
        }
    }
}

static void dispatch(void)
{
    for (uint8_t i = 0; i < KEY_TOTAL; i++) {
        Key_Dev_t *k = &s_keys[i];
        if (k->event != KEY_NULL) {
            uint8_t evt = (k->event == KEY_SHORT) ? s_evt_code[i][0]
                                                   : s_evt_code[i][1];
            k->event = KEY_NULL;
            if (s_event_cb != NULL) {
                s_event_cb(evt);
            }
        }
    }
}

/* ================================================================
 * 公共 API
 * ================================================================ */
void BSP_KEY_Init(void)
{
    GPIO_InitTypeDef cfg = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    cfg.Mode  = GPIO_MODE_INPUT;
    cfg.Pull  = GPIO_PULLUP;
    cfg.Speed = GPIO_SPEED_FREQ_LOW;

    for (uint8_t i = 0; i < KEY_TOTAL; i++) {
        cfg.Pin = s_keys[i].pin;
        HAL_GPIO_Init(s_keys[i].port, &cfg);
    }
}

void KEY_RegisterCallback(KEY_EventCb_t cb)
{
    s_event_cb = cb;
}

void KEY_Process(void)
{
    scan();
    dispatch();
}

uint8_t KEY_GetBitmap(void)
{
    uint8_t bm = 0U;
    for (uint8_t i = 0U; i < KEY_TOTAL; i++) {
        if (s_keys[i].status == KEY_PRESS)
            bm |= (uint8_t)(1U << i);
    }
    return bm;
}
