#include "mic_os.h"

LIST(os_timer_list);
LIST(os_task_list);

static os_timer_t *curr_timer = NULL;
static os_task_t  *curr_task  = NULL;
static uint16_t    last_tim_counter = 0;
static uint32_t    os_tick = 0;

/* 全局定时器句柄（HAL库必需） */
static TIM_HandleTypeDef htim14;
static TIM_HandleTypeDef htim16;
/* 全局IWDG句柄 */
static IWDG_HandleTypeDef hiwdg;

void dumphex(char *s, uint8_t *data, uint32_t size) {
    printf("%s: ", s);
    for (uint32_t i = 0; i < size; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}

uint32_t os_time_get(void) {
    /* HAL库读取定时器计数值 */
    uint16_t curr = __HAL_TIM_GET_COUNTER(&htim14);
    uint16_t diff = curr - last_tim_counter;
    if (diff > 1) {
        os_tick += diff;
        last_tim_counter = curr;
    }
    return os_tick;
}

void DELAY_US_EX(uint32_t tick) {
    /* 保留直接寄存器操作（高效，HAL库兼容） */
    TIM16->CNT = 0;
    while (TIM16->CNT < tick) { ; }
}

void DELAY_US(void) {
    uint32_t tick = 96 * 2;
    TIM16->CNT = 0;
    while (TIM16->CNT < tick) { ; }
}

void DELAY_US_HALF(void) {
    uint32_t tick = 48 * 2;
    TIM16->CNT = 0;
    while (TIM16->CNT < tick) { ; }
}

/* TIM14中断服务函数（HAL版） */
void TIM14_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim14);
}

/* HAL定时器中断回调函数 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM14) {
        os_tick++; // 原LL库的中断逻辑迁移到此处
    }
}

/* HAL定时器底层初始化（必需） */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* tim_baseHandle) {
    if(tim_baseHandle->Instance == TIM14) {
        /* 使能TIM14时钟 */
        __HAL_RCC_TIM14_CLK_ENABLE();
        /* 配置TIM14中断优先级并使能 */
        HAL_NVIC_SetPriority(TIM14_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(TIM14_IRQn);
    } else if(tim_baseHandle->Instance == TIM16) {
        /* 使能TIM16时钟 */
        __HAL_RCC_TIM16_CLK_ENABLE();
    }
}

/* HAL定时器底层反初始化（可选） */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef* tim_baseHandle) {
    if(tim_baseHandle->Instance == TIM14) {
        __HAL_RCC_TIM14_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM14_IRQn);
    } else if(tim_baseHandle->Instance == TIM16) {
        __HAL_RCC_TIM16_CLK_DISABLE();
    }
}

/* IWDG底层初始化（可选） */
void HAL_IWDG_MspInit(IWDG_HandleTypeDef* hiwdgHandle) {
    /* 使能LSI时钟（IWDG必需） */
    __HAL_RCC_LSI_ENABLE();
    while (__HAL_RCC_GET_FLAG(RCC_FLAG_LSIRDY) == RESET) { ; }
}

void os_init(void) {
    /* TIM14初始化（HAL版） */
    htim14.Instance = TIM14;
    htim14.Init.Prescaler = 48000 - 1;
    htim14.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim14.Init.Period = 0xFFFF;
    htim14.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim14.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim14) != HAL_OK) {
        Error_Handler();
    }
    /* 使能TIM14更新中断 */
    __HAL_TIM_ENABLE_IT(&htim14, TIM_IT_UPDATE);
    /* 启动TIM14计数器 */
    HAL_TIM_Base_Start(&htim14);

    /* TIM16初始化（HAL版） */
    htim16.Instance = TIM16;
    htim16.Init.Prescaler = 0;
    htim16.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim16.Init.Period = 0xFFFF;
    htim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim16) != HAL_OK) {
        Error_Handler();
    }
    HAL_TIM_Base_Start(&htim16);

    /* IWDG初始化（HAL版） */
    hiwdg.Instance = IWDG;
    hiwdg.Init.Prescaler = IWDG_PRESCALER_32;
    hiwdg.Init.Reload = 3 * 1024;
    if (HAL_IWDG_Init(&hiwdg) != HAL_OK) {
        Error_Handler();
    }

    /* 链表初始化 */
    list_init(os_timer_list);
    list_init(os_task_list);
    
    /* 修正原代码笔误（TIM3→TIM14） */
    last_tim_counter = __HAL_TIM_GET_COUNTER(&htim14);
}

void os_run(void) {
    /* HAL库喂狗操作 */
    HAL_IWDG_Refresh(&hiwdg);
            
    /* 刷新系统tick */
    uint16_t curr = __HAL_TIM_GET_COUNTER(&htim14);
    uint16_t diff = curr - last_tim_counter;
    if (diff > 1) {
        os_tick += diff;
        last_tim_counter = curr;
    }

    /* 处理定时器链表 */
    curr_timer = list_head(os_timer_list);
    while (curr_timer != NULL) {
        os_timer_t *next = curr_timer->next;
        uint32_t curr_time = os_time_get();
        if (curr_timer->en == 1 && curr_time - curr_timer->start >= curr_timer->interval) {
            curr_timer->start += curr_timer->interval;
            if (!curr_timer->repeat) curr_timer->en = 0;
            if (curr_timer->f != NULL) curr_timer->f(curr_timer, curr_timer->ptr);
        }
        curr_timer = next;
    }

    /* 处理任务链表 */
    curr_task = list_head(os_task_list);
    while (curr_task != NULL) {
        os_task_t *next = curr_task->next;
        if (curr_task->f(curr_task, curr_task->ptr) >= OS_EXITED) {
            list_remove(os_task_list, curr_task);
        }
        curr_task = next;
    }
}

/******************************** timer ********************************/

void os_timer_create(os_timer_t *timer, void (*f)(void *, void *), void *ptr) {
    if (!timer->created) {
        timer->start = 0;
        timer->interval = 0;
        timer->f = f;
        timer->ptr = ptr;
        timer->en = 0;
        timer->repeat = 0;
        timer->created = 1;
        timer->reserved = 0;
        list_add(os_timer_list, timer);
    }
}

void os_timer_start (os_timer_t *timer, uint32_t interval, uint8_t repeat, uint8_t immediate) {
    timer->start = os_time_get();
    timer->interval = interval;
    timer->repeat = repeat;
    timer->en = 1;
    timer->reserved = 0;
    if (immediate) {
        timer->start -= timer->interval;
    }
}

void os_timer_reset (os_timer_t *timer) {
    timer->start = os_time_get();
}

void os_timer_stop  (os_timer_t *timer) {
    timer->en = 0;
}

void os_timer_delete(os_timer_t *timer) {
    timer->en = 0;
    timer->created = 0;
    list_remove(os_timer_list, timer);
}

/******************************** task ********************************/

void os_task_create(os_task_t *task, int (*f)(void *, void *), void *ptr) {
    task->created = 1;
    task->lc = NULL;
    task->f = f;
    task->ptr = ptr;
    task->events = 0;
    task->waits = 0;
    task->timestamp = 0;
    list_add(os_task_list, task);
}

void os_task_delete(os_task_t *task) {
    task->created = 0;
    list_remove(os_task_list, task);
}

/* 错误处理函数（可根据硬件自定义，如指示灯闪烁） */
void Error_Handler(void) {
    while(1) {
        /* 示例：闪烁LED（需根据硬件修改） */
        // HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
        // HAL_Delay(500);
    }
}