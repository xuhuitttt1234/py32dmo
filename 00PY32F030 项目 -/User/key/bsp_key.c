#include "key/bsp_key.h"
#include "led/bsp_led.h"

uint8_t Key_num;

// ?【根治#137核心1】数组定义：static 普通数组 无任何const修饰 → 绝对可写内存区
// 按键硬件参数表 - PA15/PB3/PB4/PB5 上拉输入，配置不变
static KEY_DEV key_dev[KEY_TOTAL] = 
{
    {GPIOA, GPIO_PIN_7, KEY_LOW_ACTIVE, KEY_IDLE, KEY_NULL, 0, 0, 0},
//    {GPIOB, GPIO_PIN_3,  KEY_LOW_ACTIVE, KEY_IDLE, KEY_NULL, 0, 0, 0},
//    {GPIOB, GPIO_PIN_4,  KEY_LOW_ACTIVE, KEY_IDLE, KEY_NULL, 0, 0, 0},
//    {GPIOB, GPIO_PIN_5,  KEY_LOW_ACTIVE, KEY_IDLE, KEY_NULL, 0, 0, 0},
};

// 自动换算计数阈值，无需修改
#define FILT_CNT_MAX  (KEY_FILTER_TIME / KEY_SCAN_PERIOD)
#define LONG_CNT_MAX  (KEY_LONG_TIME / KEY_SCAN_PERIOD)

// 私有函数：读取按键实际电平状态
static uint8_t KEY_Read_Pin(KEY_DEV *pkey)
{
    return (HAL_GPIO_ReadPin(pkey->gpio_port, pkey->gpio_pin) == GPIO_PIN_RESET) ? 1 : 0;
}

// 按键GPIO初始化 - 极简写法 无冗余判断
void BSP_KEY_Init(void)
{
    GPIO_InitTypeDef gpio_conf = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    for(uint8_t i = 0; i < KEY_TOTAL; i++)
    {
        gpio_conf.Pin   = key_dev[i].gpio_pin;
        gpio_conf.Mode  = GPIO_MODE_INPUT;
        gpio_conf.Pull  = GPIO_PULLUP;
        gpio_conf.Speed = GPIO_SPEED_FREQ_LOW;
        HAL_GPIO_Init(key_dev[i].gpio_port, &gpio_conf);
    }
}

// ?【根治#137核心2】所有结构体成员直接访问 无指针强制转换 → 编译器无只读误判
// 按键核心扫描：消抖+短按+长按 三合一极简状态机【行业通用最优写法】
void KEY_Scan_Task(void)
{
    uint8_t curr_sta = 0;
    for(uint8_t i = 0; i < KEY_TOTAL; i++)
    {
        curr_sta = KEY_Read_Pin(&key_dev[i]);
        // 消抖逻辑：电平变化则计数，稳定后更新状态
        if(curr_sta != key_dev[i].status)
        {
            if(++key_dev[i].filter_cnt >= FILT_CNT_MAX)
            {
                key_dev[i].status = curr_sta;
                key_dev[i].filter_cnt = 0;
            }
        }
        else
        {
            key_dev[i].filter_cnt = 0;
        }
        
        // 按键按下处理：计数+长按判定
        if(key_dev[i].status == KEY_PRESS)
        {
            if(++key_dev[i].press_cnt >= LONG_CNT_MAX && key_dev[i].long_flag == 0)
            {
                key_dev[i].event = KEY_LONG;
                key_dev[i].long_flag = 1;
            }
        }
        // 按键松开处理：短按判定+参数复位
        else
        {
            if(key_dev[i].press_cnt > 0 && key_dev[i].long_flag == 0)
            {
                key_dev[i].event = KEY_SHORT;
            }
            key_dev[i].press_cnt = 0;
            key_dev[i].long_flag = 0;
        }
    }
}

// 读取单个按键事件 - 读后清标志【行业标准接口】
//uint8_t KEY_Get_Event(uint8_t key_idx)
//{
//    if(key_idx >= KEY_TOTAL) return KEY_NULL;
//    uint8_t res = key_dev[key_idx].event;
//    key_dev[key_idx].event = KEY_NULL;
//    return res;
//}

// 按键事件解析【你的业务核心：单击1/3/5/7 长按2/4/6/8】无冗余
uint8_t  KEY_Event_Proc(void)
{
    
uint8_t key_num = 0;
    // KEY1
    if(key_dev[KEY_NUM_1].event == KEY_SHORT) 
		{
			key_num = 1;
			ToggleLed(0);
			ToggleLed(1);
		}
    else if(key_dev[KEY_NUM_1].event == KEY_LONG)  
		{
			key_num = 2;
			ToggleLed(0);
			ToggleLed(1);
    // KEY2
		}
    else if(key_dev[KEY_NUM_2].event == KEY_SHORT) key_num = 3;
    else if(key_dev[KEY_NUM_2].event == KEY_LONG)  key_num = 4;
    // KEY3
    else if(key_dev[KEY_NUM_3].event == KEY_SHORT) key_num = 5;
    else if(key_dev[KEY_NUM_3].event == KEY_LONG)  key_num = 6;
    // KEY4
    else if(key_dev[KEY_NUM_4].event == KEY_SHORT) key_num = 7;
    else if(key_dev[KEY_NUM_4].event == KEY_LONG)  key_num = 8;

    // 清空所有事件标志，无冗余函数
    for(uint8_t i = 0; i < KEY_TOTAL; i++)
    {
        key_dev[i].event = KEY_NULL;
    }
		return  key_num;
}