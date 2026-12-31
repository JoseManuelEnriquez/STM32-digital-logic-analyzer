#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    HAL_OK = 0x00U,
    HAL_ERROR = 0x01U,
    HAL_BUSY = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

#define HAL_MAX_DELAY 0xFFFFFFFFU

#endif // STM32F4XX_HAL_H
