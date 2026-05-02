/*
 * os_port.c — 硬件移植层实现（PY32F0xx / HAL库）
 *
 * 换平台时只需重写此文件，其余文件保持不变。
 *
 * 定时器分配：
 *   TIM14 — 系统 tick（48MHz / 48000 = 1kHz，每 tick 约 1ms）
 *   TIM16 — 微秒延时（96MHz 无分频，CNT 每 tick 约 10.4ns，
 *            延时 N us 时等待 CNT < N*96）
 *
 * 看门狗：
 *   IWDG，LSI≈40kHz，Prescaler=32 → 0.8ms/tick
 *   Reload = 3*1024 = 3072 → 超时约 2.46s
 */

#include "os_port.h"

/* ----------------------------------------------------------------
 * 私有变量（仅本文件可见）
 * ---------------------------------------------------------------- */
static TIM_HandleTypeDef  htim14;
static TIM_HandleTypeDef  htim16;

static volatile uint32_t  os_tick          = 0;  /* 溢出累加（中断递增） */
static          uint16_t  last_tim_counter = 0;  /* 上次读取的计数值 */

/* ================================================================
 * Tick 实现
 * ================================================================ */

/**
 * 读取系统 tick。
 * TIM14 自由运行，每次调用计算与上次的差值并累加到 os_tick。
 * TIM14 溢出时中断额外递增 os_tick，防止漏计。
 */
uint32_t os_port_tick_get(void) {
    uint32_t tick;
    uint16_t curr = __HAL_TIM_GET_COUNTER(&htim14);
    uint16_t diff = curr - last_tim_counter;
    /* 临界区同时保护写入和读取，避免中断在两者之间插入修改 os_tick */
    OS_ENTER_CRITICAL();
    if (diff > 0) {
        os_tick += diff;
        last_tim_counter = curr;
    }
    tick = os_tick;
    OS_EXIT_CRITICAL();
    return tick;
}

/* TIM14 溢出中断：补偿计数值回零时的差值（已在 os_port_tick_get 中计入） */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM14) {
        /* 溢出时 diff 已经正确覆盖了 0xFFFF 回绕，此处无需额外操作。
         * 若希望完全依赖中断驱动，可在此递增固定量并去掉 os_port_tick_get
         * 中的差值计算，两种方式任选其一即可。 */
        (void)0;
    }
}

/* TIM14 中断向量 */
void TIM14_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim14);
}

/* ================================================================
 * 延时实现（直接操作寄存器，保证精度）
 * ================================================================ */

void os_port_delay_us(uint32_t us) {
    /* TIM16 无分频，CNT 频率 = CPU 频率，等待 us * OS_CPU_FREQ_MHZ 个 tick ≈ us 微秒 */
    TIM16->CNT = 0;
    while (TIM16->CNT < us * OS_CPU_FREQ_MHZ) { ; }
}

void os_port_delay_us_half(void) {
    /* 约 0.5us：OS_CPU_FREQ_MHZ / 2 个 tick */
    TIM16->CNT = 0;
    while (TIM16->CNT < (OS_CPU_FREQ_MHZ / 2U)) { ; }
}

/* ================================================================
 * 看门狗
 * ================================================================ */

void os_port_watchdog_feed(void) {
    IWDG->KR = 0xAAAA;
 

}


void Iwdg_Init(void)
{




				/* --- IWDG：LSI≈40kHz, /32, Reload=3072 ≈ 2.46s --- */
				/* --- IWDG: LSI≈40kHz, /128, Reload=3072 ≈ 9.83s --- */
						/* 开启LSI */
		RCC->CSR |= RCC_CSR_LSION;
		while (!(RCC->CSR & RCC_CSR_LSIRDY)); // 等待LSI就绪

		/* 然后再初始化IWDG */
		IWDG->KR = 0x5555;
		while (IWDG->SR & 0x01);
		IWDG->PR = 3;
		while (IWDG->SR & 0x02);
		IWDG->RLR = 0xFFF;
		IWDG->KR = 0xCCCC;
		IWDG->KR = 0xAAAA;


}

/* ================================================================
 * 初始化
 * ================================================================ */

void os_port_init(void) {
    /* --- TIM14：系统 tick，48MHz/48000 = 1kHz --- */
    htim14.Instance               = TIM14;
    htim14.Init.Prescaler         = 48000 - 1;
    htim14.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim14.Init.Period            = 0xFFFF;
    htim14.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim14.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim14) != HAL_OK) Error_Handler();
    __HAL_TIM_ENABLE_IT(&htim14, TIM_IT_UPDATE);
    HAL_TIM_Base_Start(&htim14);
    last_tim_counter = __HAL_TIM_GET_COUNTER(&htim14);

    /* --- TIM16：微秒延时，96MHz 无分频 --- */
    htim16.Instance               = TIM16;
    htim16.Init.Prescaler         = 0;
    htim16.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim16.Init.Period            = 0xFFFF;
    htim16.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim16) != HAL_OK) Error_Handler();
    HAL_TIM_Base_Start(&htim16);
    //Iwdg_Init( );

}

/* ================================================================
 * HAL MSP 回调（HAL 框架必需）
 * ================================================================ */

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM14) {
        __HAL_RCC_TIM14_CLK_ENABLE();
        HAL_NVIC_SetPriority(TIM14_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(TIM14_IRQn);
    } else if (htim->Instance == TIM16) {
        __HAL_RCC_TIM16_CLK_ENABLE();
    }
}

void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM14) {
        __HAL_RCC_TIM14_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM14_IRQn);
    } else if (htim->Instance == TIM16) {
        __HAL_RCC_TIM16_CLK_DISABLE();
    }
}

void HAL_IWDG_MspInit(IWDG_HandleTypeDef *hiwdgHandle) {
    (void)hiwdgHandle;
    __HAL_RCC_LSI_ENABLE();
    while (__HAL_RCC_GET_FLAG(RCC_FLAG_LSIRDY) == RESET) { ; }
}

/* ================================================================
 * 错误处理
 * ================================================================ */

void Error_Handler(void) {
    __disable_irq();
    /* 可在此写入备份寄存器保存错误码，方便复位后读取 */
    NVIC_SystemReset();
}
