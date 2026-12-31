#ifndef STM32F4XX_HAL_UART_H
#define STM32F4XX_HAL_UART_H

#include "stm32f4xx_hal.h"

typedef struct {
    uint32_t Instance;
} UART_HandleTypeDef;

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    const uint8_t *pData,
                                    uint16_t Size,
                                    uint32_t Timeout);
HAL_StatusTypeDef HAL_UART_Receive(UART_HandleTypeDef *huart,
                                   uint8_t *pData,
                                   uint16_t Size,
                                   uint32_t Timeout);

#endif // STM32F4XX_HAL_UART_H
