#ifndef DMA_GPIO_H
#define DMA_GPIO_H
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_dma.h"

/** Número máximo de muestras que se pueden anunciar y capturar. */
#define DMA_GPIO_MAX_CAPTURE_SAMPLES 4096U
/** Tamaño del buffer circular compartido por capturas con y sin trigger. */
#define DMA_GPIO_BUFFER_SAMPLES (DMA_GPIO_MAX_CAPTURE_SAMPLES * 3U)

/** Modo de transferencia DMA usado durante una captura. */
typedef enum {
    DMA_GPIO_MODE_NORMAL = 0U,   /**< Transfiere las muestras pedidas y se detiene. */
    DMA_GPIO_MODE_CIRCULAR = 1U  /**< Da vueltas sobre el buffer para búsqueda de trigger. */
} DMA_GPIO_Mode;

/**
 * Inicializa PC0–PC7 (GPIOC) como entradas y configura DMA2 Stream 5 para
 * leer GPIOC->IDR.
 * @return HAL_OK si la configuración se aplica; HAL_ERROR en caso contrario.
 */
HAL_StatusTypeDef DMA_GPIO_Init(void);

/**
 * Arranca una transferencia DMA desde GPIOC->IDR al buffer de captura.
 * @param samples Número de muestras a transferir (en modo circular se usa el buffer completo).
 * @param mode Modo normal (captura sin trigger) o circular (captura con trigger).
 * @return HAL_OK si arranca; HAL_BUSY si hay otra transferencia activa; HAL_ERROR si los parámetros no son válidos.
 */
HAL_StatusTypeDef DMA_GPIO_Start(uint32_t samples, DMA_GPIO_Mode mode);

/**
 * Detiene la transferencia DMA si sigue activa.
 * @return HAL_OK si el DMA queda libre; estado HAL de error si no se puede detener.
 */
HAL_StatusTypeDef DMA_GPIO_Stop(void);

/**
 * Devuelve la dirección del buffer de muestras capturadas.
 * @return Puntero constante al buffer estático.
 */
const uint8_t *DMA_GPIO_GetBuffer(void);

/**
 * Devuelve la cantidad de muestras que el DMA ha completado hasta el momento.
 * @return Muestras completadas; en modo normal vale el total solo tras el callback de fin.
 */
uint32_t DMA_GPIO_GetCompletedSamples(void);

/**
 * Indica si se ha producido un error de transferencia DMA desde el último arranque.
 * @return 1 si hay error; 0 en caso contrario.
 */
uint8_t DMA_GPIO_HasError(void);

#endif // DMA_GPIO_H
