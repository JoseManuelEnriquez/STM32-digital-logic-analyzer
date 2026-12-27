#include "TIMER.h"

/**
 * Frecuencia de referencia que usa el driver ols de libsigrok para calcular
 * el divisor SUMP: samplerate = 100 MHz / (divider + 1).
 */
#define TIMER_OLS_REFERENCE_HZ 100000000ULL

static TIM_HandleTypeDef htim1 = {0};
static uint64_t timer_clock_hz;

HAL_StatusTypeDef TIMER_Init(void)
{
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0U;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = 0xFFFFU;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0U;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&htim1) != HAL_OK) {
        return HAL_ERROR;
    }

    /* TIM1 pertenece a APB2: si el prescaler no es 1, el reloj del timer se duplica. */
    timer_clock_hz = HAL_RCC_GetPCLK2Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE2) != 0U) {
        timer_clock_hz *= 2U;
    }

    return TIMER_SetDivider(TIMER_DEFAULT_DIVIDER);
}

HAL_StatusTypeDef TIMER_SetDivider(uint32_t divider)
{
    uint32_t divisor;
    uint32_t prescaler_divisor;
    uint32_t period_divisor;
    uint64_t ticks64;

    if (timer_clock_hz == 0U || (htim1.Instance->CR1 & TIM_CR1_CEN) != 0U) {
        return HAL_ERROR;
    }

    /*
     * El driver ols calcula divider = 100 MHz / frecuencia_deseada - 1.
     * Por tanto el timer debe generar una muestra cada:
     *   ticks = reloj_timer * (divider + 1) / 100 MHz
     * Con 16 MHz: divider 99 -> 16 ticks (1 Msps); divider 999 -> 160 ticks (100 kSps).
     */
    ticks64 = ((uint64_t)timer_clock_hz * ((uint64_t)divider + 1U)
               + (TIMER_OLS_REFERENCE_HZ / 2U)) / TIMER_OLS_REFERENCE_HZ;
    if (ticks64 == 0U) {
        ticks64 = 1U;
    }
    if (ticks64 > 0xFFFFFFFFULL) {
        ticks64 = 0xFFFFFFFFULL;
    }
    divisor = (uint32_t)ticks64;

    prescaler_divisor = (divisor + 0xFFFFU) / 0x10000U;
    if (prescaler_divisor == 0U) {
        prescaler_divisor = 1U;
    }

    period_divisor = (divisor + (prescaler_divisor / 2U)) /
                     prescaler_divisor;
    if (period_divisor == 0U) {
        period_divisor = 1U;
    }

    __HAL_TIM_SET_PRESCALER(&htim1, prescaler_divisor - 1U);
    __HAL_TIM_SET_AUTORELOAD(&htim1, period_divisor - 1U);
    __HAL_TIM_SET_COUNTER(&htim1, 0U);
    __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_UPDATE);

    return HAL_OK;
}

HAL_StatusTypeDef TIMER_Start(void)
{
    __HAL_TIM_SET_COUNTER(&htim1, 0U);
    __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_UPDATE);
    __HAL_TIM_ENABLE_DMA(&htim1, TIM_DMA_UPDATE);

    if (HAL_TIM_Base_Start(&htim1) != HAL_OK) {
        __HAL_TIM_DISABLE_DMA(&htim1, TIM_DMA_UPDATE);
        return HAL_ERROR;
    }

    return HAL_OK;
}

HAL_StatusTypeDef TIMER_Stop(void)
{
    __HAL_TIM_DISABLE_DMA(&htim1, TIM_DMA_UPDATE);
    return HAL_TIM_Base_Stop(&htim1);
}

uint32_t TIMER_GetClockHz(void)
{
    return (uint32_t)timer_clock_hz;
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1) {
        __HAL_RCC_TIM1_CLK_ENABLE();
    }
}
