#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_tim.h"

/** Divisor SUMP por defecto: 1 Msps con referencia OLS de 100 MHz y timer de 16 MHz. */
#define TIMER_DEFAULT_DIVIDER 99U

/**
 * Inicializa TIM1 como reloj de muestreo y calcula su reloj real desde APB2.
 * @return HAL_OK si la inicialización y el divisor por defecto son válidos.
 */
HAL_StatusTypeDef TIMER_Init(void);

/**
 * Configura el periodo del timer para la frecuencia pedida por el host SUMP.
 * El divisor es relativo a la referencia de 100 MHz del driver ols: los ticks
 * por muestra se obtienen como reloj_timer * (divider + 1) / 100 MHz.
 * @param divider Divisor SUMP recibido del host.
 * @return HAL_OK si se aplica; HAL_ERROR si el timer no está inicializado o ya corre.
 */
HAL_StatusTypeDef TIMER_SetDivider(uint32_t divider);

/**
 * Arranca el timer y habilita su petición DMA por evento de actualización.
 * @return HAL_OK si arranca; estado HAL de error en caso contrario.
 */
HAL_StatusTypeDef TIMER_Start(void);

/**
 * Detiene el timer y deshabilita su petición DMA de actualización.
 * @return HAL_OK si se detiene; estado HAL de error en caso contrario.
 */
HAL_StatusTypeDef TIMER_Stop(void);

/**
 * Devuelve el reloj real del timer en Hz (base anunciada en metadatos SUMP).
 * @return Frecuencia del reloj del timer en Hz; 0 si no está inicializado.
 */
uint32_t TIMER_GetClockHz(void);

/**
 * Inicializa el reloj de TIM1 desde la capa MSP de HAL.
 * @param htim Handle del timer que se inicializa.
 */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim);

#endif
