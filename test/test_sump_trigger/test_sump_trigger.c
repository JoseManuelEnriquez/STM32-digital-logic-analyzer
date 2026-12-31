#include <stdint.h>
#include <string.h>
#include <unity.h>

#include "../../src/SUMP.c"

static uint8_t host_dma_buffer[DMA_GPIO_BUFFER_SAMPLES];

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    const uint8_t *pData,
                                    uint16_t Size,
                                    uint32_t Timeout)
{
    (void)huart;
    (void)pData;
    (void)Size;
    (void)Timeout;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Receive(UART_HandleTypeDef *huart,
                                   uint8_t *pData,
                                   uint16_t Size,
                                   uint32_t Timeout)
{
    (void)huart;
    (void)pData;
    (void)Size;
    (void)Timeout;
    return HAL_TIMEOUT;
}

HAL_StatusTypeDef TIMER_SetDivider(uint32_t divider)
{
    (void)divider;
    return HAL_OK;
}

HAL_StatusTypeDef TIMER_Start(void)
{
    return HAL_OK;
}

HAL_StatusTypeDef TIMER_Stop(void)
{
    return HAL_OK;
}

uint32_t TIMER_GetClockHz(void)
{
    return 16000000U;
}

HAL_StatusTypeDef DMA_GPIO_Start(uint32_t samples, DMA_GPIO_Mode mode)
{
    (void)samples;
    (void)mode;
    return HAL_OK;
}

HAL_StatusTypeDef DMA_GPIO_Stop(void)
{
    return HAL_OK;
}

const uint8_t *DMA_GPIO_GetBuffer(void)
{
    return host_dma_buffer;
}

uint32_t DMA_GPIO_GetCompletedSamples(void)
{
    return 0U;
}

uint8_t DMA_GPIO_HasError(void)
{
    return 0U;
}

static void reset_state(void)
{
    uint8_t stage;

    requested_samples = DMA_GPIO_MAX_CAPTURE_SAMPLES;
    post_trigger_samples = DMA_GPIO_MAX_CAPTURE_SAMPLES;
    for (stage = 0U; stage < SUMP_TRIGGER_STAGES; stage++) {
        trigger_masks[stage] = 0U;
        trigger_values[stage] = 0U;
    }
    trigger_stage_count = 0U;
    trigger_fire_stage = 0U;
    trigger_fire_configured = 0U;
    trigger_current_stage = 0U;
    trigger_found = 0U;
    capture_start_index = 0U;
    capture_end_index = requested_samples;
    capture_trigger_enabled = 0U;
    processed_samples = 0U;
    sump_state = SUMP_STATE_IDLE;
    sample_divider = TIMER_DEFAULT_DIVIDER;
    flow_paused = 0U;
    command = 0U;
    command_argument_count = 0U;
    memset(command_arguments, 0, sizeof(command_arguments));
}

static void configure_single_trigger(uint32_t mask, uint32_t value)
{
    trigger_masks[0] = mask;
    trigger_values[0] = value;
    trigger_stage_count = 1U;
    trigger_fire_stage = 0U;
    trigger_fire_configured = 1U;
    trigger_current_stage = 0U;
    trigger_found = 0U;
}

static void send_capture_size(uint16_t read_raw, uint16_t post_raw)
{
    uint8_t command_bytes[5];

    command_bytes[0] = SUMP_CMD_CAPTURE_SIZE;
    command_bytes[1] = (uint8_t)(read_raw & 0xFFU);
    command_bytes[2] = (uint8_t)(read_raw >> 8U);
    command_bytes[3] = (uint8_t)(post_raw & 0xFFU);
    command_bytes[4] = (uint8_t)(post_raw >> 8U);

    for (uint8_t i = 0U; i < sizeof(command_bytes); i++) {
        TEST_ASSERT_EQUAL(HAL_OK, SUMP_HandleCommand(command_bytes[i]));
    }
}

void setUp(void)
{
    reset_state();
}

void tearDown(void)
{
}

void test_has_trigger_requires_valid_configuration_and_low_mask(void)
{
    TEST_ASSERT_EQUAL_UINT8(0U, SUMP_HasTrigger());

    trigger_fire_configured = 1U;
    trigger_fire_stage = 0U;
    trigger_stage_count = 0U;
    TEST_ASSERT_EQUAL_UINT8(0U, SUMP_HasTrigger());

    trigger_stage_count = 1U;
    trigger_masks[0] = 0U;
    TEST_ASSERT_EQUAL_UINT8(0U, SUMP_HasTrigger());

    trigger_masks[0] = 0x01U;
    TEST_ASSERT_EQUAL_UINT8(1U, SUMP_HasTrigger());

    /* Bits fuera de los 8 canales no configuran un trigger. */
    trigger_masks[0] = 0x100U;
    TEST_ASSERT_EQUAL_UINT8(0U, SUMP_HasTrigger());

    trigger_fire_stage = 2U;
    trigger_stage_count = 2U;
    trigger_masks[0] = 0U;
    trigger_masks[1] = 0x02U;
    trigger_masks[2] = 0U;
    TEST_ASSERT_EQUAL_UINT8(0U, SUMP_HasTrigger());

    trigger_stage_count = 3U;
    TEST_ASSERT_EQUAL_UINT8(1U, SUMP_HasTrigger());
}

void test_capture_size_command_calculates_pre_and_post(void)
{
    send_capture_size(24U, 6U);
    TEST_ASSERT_EQUAL_UINT32(100U, requested_samples);
    TEST_ASSERT_EQUAL_UINT32(28U, post_trigger_samples);
    TEST_ASSERT_EQUAL_UINT32(72U, requested_samples - post_trigger_samples);

    send_capture_size(1024U, 65535U);
    TEST_ASSERT_EQUAL_UINT32(DMA_GPIO_MAX_CAPTURE_SAMPLES,
                             requested_samples);
    TEST_ASSERT_EQUAL_UINT32(DMA_GPIO_MAX_CAPTURE_SAMPLES,
                             post_trigger_samples);
    TEST_ASSERT_EQUAL_UINT32(0U,
                             requested_samples - post_trigger_samples);

    send_capture_size(24U, 99U);
    TEST_ASSERT_EQUAL_UINT32(100U, requested_samples);
    TEST_ASSERT_EQUAL_UINT32(100U, post_trigger_samples);
    TEST_ASSERT_EQUAL_UINT32(0U, requested_samples - post_trigger_samples);
}

void test_trigger_waits_for_pre_history_and_sets_first_window(void)
{
    requested_samples = 100U;
    post_trigger_samples = 28U;
    /* SUMP_StartAcquisition inicializa la ventana con requested_samples. */
    capture_end_index = requested_samples;
    configure_single_trigger(0x01U, 0x01U);

    SUMP_CheckTrigger(71U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(0U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(0U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(100U, capture_end_index);

    SUMP_CheckTrigger(72U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(0U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(100U, capture_end_index);
}

void test_trigger_window_for_later_sample_and_position(void)
{
    requested_samples = 100U;
    post_trigger_samples = 28U;
    configure_single_trigger(0x05U, 0x01U);

    /* El bit 1 no está en la máscara: debe ignorarse. */
    SUMP_CheckTrigger(150U, 0x03U);

    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(78U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(178U, capture_end_index);
    TEST_ASSERT_EQUAL_UINT32(100U,
                             capture_end_index - capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(72U, 150U - capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(28U, capture_end_index - 150U);
    TEST_ASSERT_EQUAL_UINT32(requested_samples - post_trigger_samples,
                             150U - capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(post_trigger_samples,
                             capture_end_index - 150U);
}

void test_trigger_mask_and_value_comparison(void)
{
    requested_samples = 100U;
    post_trigger_samples = 100U;
    configure_single_trigger(0x05U, 0x01U);

    /* Bits fuera de la máscara distintos, bits enmascarados correctos. */
    SUMP_CheckTrigger(10U, 0x0BU);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);

    reset_state();
    requested_samples = 100U;
    post_trigger_samples = 100U;
    configure_single_trigger(0x05U, 0x01U);

    /* Bit enmascarado (bit 2) distinto del valor esperado. */
    SUMP_CheckTrigger(10U, 0x05U);
    TEST_ASSERT_EQUAL_UINT8(0U, trigger_found);

    reset_state();
    requested_samples = 100U;
    post_trigger_samples = 100U;
    configure_single_trigger(0x05U, 0x81U);
    SUMP_CheckTrigger(10U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);

    reset_state();
    requested_samples = 100U;
    post_trigger_samples = 100U;
    configure_single_trigger(0U, 0U);
    SUMP_CheckTrigger(10U, 0x00U);
    TEST_ASSERT_EQUAL_UINT8(0U, trigger_found);
}

void test_multi_stage_trigger_advances_and_fires_at_final_stage(void)
{
    requested_samples = 100U;
    post_trigger_samples = 20U;
    trigger_masks[0] = 0x01U;
    trigger_values[0] = 0x01U;
    trigger_masks[1] = 0x02U;
    trigger_values[1] = 0x02U;
    trigger_stage_count = 2U;
    trigger_fire_stage = 1U;
    trigger_fire_configured = 1U;
    trigger_current_stage = 0U;
    trigger_found = 0U;

    SUMP_CheckTrigger(80U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(0U, trigger_found);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_current_stage);

    SUMP_CheckTrigger(81U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(0U, trigger_found);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_current_stage);

    SUMP_CheckTrigger(82U, 0x03U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(2U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(102U, capture_end_index);
    TEST_ASSERT_EQUAL_UINT32(80U, 82U - capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(20U, capture_end_index - 82U);
}

void test_trigger_latches_after_first_match(void)
{
    requested_samples = 100U;
    post_trigger_samples = 30U;
    configure_single_trigger(0x01U, 0x01U);

    SUMP_CheckTrigger(100U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(30U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(130U, capture_end_index);

    SUMP_CheckTrigger(120U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(30U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(130U, capture_end_index);
}

void test_post_equal_requested_triggers_at_index_zero(void)
{
    requested_samples = 100U;
    post_trigger_samples = 100U;
    configure_single_trigger(0x01U, 0x01U);

    SUMP_CheckTrigger(0U, 0x01U);
    TEST_ASSERT_EQUAL_UINT8(1U, trigger_found);
    TEST_ASSERT_EQUAL_UINT32(0U, capture_start_index);
    TEST_ASSERT_EQUAL_UINT32(100U, capture_end_index);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_has_trigger_requires_valid_configuration_and_low_mask);
    RUN_TEST(test_capture_size_command_calculates_pre_and_post);
    RUN_TEST(test_trigger_waits_for_pre_history_and_sets_first_window);
    RUN_TEST(test_trigger_window_for_later_sample_and_position);
    RUN_TEST(test_trigger_mask_and_value_comparison);
    RUN_TEST(test_multi_stage_trigger_advances_and_fires_at_final_stage);
    RUN_TEST(test_trigger_latches_after_first_match);
    RUN_TEST(test_post_equal_requested_triggers_at_index_zero);
    return UNITY_END();
}
