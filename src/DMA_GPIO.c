#include "DMA_GPIO.h"

static DMA_HandleTypeDef hdma_gpio = {0};
static uint8_t capture_buffer[DMA_GPIO_BUFFER_SAMPLES];
static volatile uint32_t completed_samples;
static volatile uint32_t normal_transfer_samples;
static volatile uint8_t circular_capture;
static volatile uint8_t dma_error;

static void DMA_GPIO_HalfComplete(DMA_HandleTypeDef *hdma)
{
    if (hdma != &hdma_gpio) {
        return;
    }

    if (circular_capture != 0U) {
        completed_samples += DMA_GPIO_BUFFER_SAMPLES / 2U;
    }
}

static void DMA_GPIO_Complete(DMA_HandleTypeDef *hdma)
{
    if (hdma != &hdma_gpio) {
        return;
    }

    if (circular_capture != 0U) {
        completed_samples += DMA_GPIO_BUFFER_SAMPLES / 2U;
    } else {
        completed_samples = normal_transfer_samples;
    }
}

static void DMA_GPIO_Error(DMA_HandleTypeDef *hdma)
{
    if (hdma == &hdma_gpio) {
        dma_error = 1U;
    }
}

HAL_StatusTypeDef DMA_GPIO_Init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();

    /* GPIOA (USART2 en PA2/PA3) lo habilita LOGGER; aquí solo se usa GPIOC. */

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
               GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(GPIOC, &gpio);

    /*
     * TIM1_UP -> DMA2 Stream 5, canal 6 (RM0383, tabla 28, pág. 171).
     * DMA2 accede a GPIOC, en AHB1, por su puerto periférico
     * (RM0383, §2.1 y §9.3.1).
     */
    hdma_gpio.Instance = DMA2_Stream5;
    hdma_gpio.Init.Channel = DMA_CHANNEL_6;
    hdma_gpio.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_gpio.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_gpio.Init.MemInc = DMA_MINC_ENABLE;
    hdma_gpio.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_gpio.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_gpio.Init.Mode = DMA_NORMAL;
    hdma_gpio.Init.Priority = DMA_PRIORITY_VERY_HIGH;
    hdma_gpio.Init.FIFOMode = DMA_FIFOMODE_DISABLE;

    if (HAL_DMA_Init(&hdma_gpio) != HAL_OK) {
        return HAL_ERROR;
    }

    hdma_gpio.XferHalfCpltCallback = DMA_GPIO_HalfComplete;
    hdma_gpio.XferCpltCallback = DMA_GPIO_Complete;
    hdma_gpio.XferErrorCallback = DMA_GPIO_Error;

    HAL_NVIC_SetPriority(DMA2_Stream5_IRQn, 0U, 0U);
    HAL_NVIC_EnableIRQ(DMA2_Stream5_IRQn);

    return HAL_OK;
}

HAL_StatusTypeDef DMA_GPIO_Start(uint32_t samples, DMA_GPIO_Mode mode)
{
    uint32_t transfer_samples;
    HAL_StatusTypeDef status;

    if ((samples == 0U) || (samples > DMA_GPIO_BUFFER_SAMPLES)) {
        return HAL_ERROR;
    }
    if (hdma_gpio.State != HAL_DMA_STATE_READY) {
        return HAL_BUSY;
    }

    completed_samples = 0U;
    dma_error = 0U;
    normal_transfer_samples = samples;

    if (mode == DMA_GPIO_MODE_CIRCULAR) {
        circular_capture = 1U;
        hdma_gpio.Init.Mode = DMA_CIRCULAR;
        hdma_gpio.Instance->CR |= DMA_SxCR_CIRC;
        transfer_samples = DMA_GPIO_BUFFER_SAMPLES;
    } else {
        circular_capture = 0U;
        hdma_gpio.Init.Mode = DMA_NORMAL;
        hdma_gpio.Instance->CR &= ~DMA_SxCR_CIRC;
        transfer_samples = samples;
    }

    /* HAL_DMA_Start_IT limpia los flags de la transferencia anterior. */
    status = HAL_DMA_Start_IT(&hdma_gpio,
                              (uint32_t)(uintptr_t)&GPIOC->IDR,
                              (uint32_t)(uintptr_t)capture_buffer,
                              transfer_samples);
    return status;
}

HAL_StatusTypeDef DMA_GPIO_Stop(void)
{
    /* En modo normal el DMA ya queda libre al completar la transferencia. */
    if (hdma_gpio.State == HAL_DMA_STATE_READY) {
        return HAL_OK;
    }
    if (hdma_gpio.State != HAL_DMA_STATE_BUSY) {
        return HAL_ERROR;
    }

    return HAL_DMA_Abort(&hdma_gpio);
}

const uint8_t *DMA_GPIO_GetBuffer(void)
{
    return capture_buffer;
}

uint32_t DMA_GPIO_GetCompletedSamples(void)
{
    return completed_samples;
}

uint8_t DMA_GPIO_HasError(void)
{
    return dma_error;
}

void DMA2_Stream5_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_gpio);
}
