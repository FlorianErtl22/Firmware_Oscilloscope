/*
 * adc_cntrl.c
 *
 *  Created on: Dec 11, 2025
 *      Author: Florian
 */
#include "adc_cntrl.h"
#include <stdint.h>
#include "lwip.h"
#include "stm32h7xx_hal.h"
#include "stm32h7xx_hal_adc.h"
#include "stm32h7xx_hal_tim.h"
#include "adc.h"
// for ring buffer callbacks
#include "dsp_task.h"
#include "common.h"
#include "trigger_detection.h"
#include <string.h>

t_adc_params adc_params;
extern osMessageQueueId_t ADC_dataHandle;

/**
 * @brief  Initializes, calibrates, and starts a timer-triggered ADC using DMA.
 * * @details This function safely halts any ongoing ADC and Timer operations before
 * forcing a new hardware calibration. It then primes the DMA controller
 * with the provided buffer and restarts the peripherals in the correct
 * sequence (ADC first, then Timer trigger).
 * * @param  hadc Pointer to the ADC handle (e.g., &hadc1).
 * @param  htim Pointer to the Timer handle used as the ADC trigger (e.g., &htim2).
 * @param  dma_buf Pointer to the memory buffer where DMA will store the ADC readings.
 * @param  len_tx_buf The number of data items to transfer via DMA.
 * * @note   The ADC is calibrated for single-ended offset. If differential
 * calibration is needed, this function must be modified.
 * @warning If HAL_ADCEx_Calibration_Start fails, the system will halt in Error_Handler().
 */
void init_adc(ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim, uint16_t *dma_buf, uint32_t len_tx_buf)
{
    HAL_TIM_Base_Stop(htim);
    HAL_ADC_Stop_DMA(hadc);

    if (HAL_ADCEx_Calibration_Start(hadc, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_ADC_Start_DMA(hadc, (uint32_t *)dma_buf, len_tx_buf) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_TIM_Base_Start(htim) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * @brief  Updates the ADC and Timer hardware configuration at runtime.
 * * @details Safely stops the hardware peripherals, applies new resolution, prescaler,
 * and timer period values from the provided parameter structure, and
 * re-initializes the STM32 HAL structs.
 * * @param  params Pointer to the struct containing the new configuration values.
 * @param  hadc Pointer to the ADC handle to be updated.
 * @param  htim Pointer to the Timer handle to be updated.
 * * @note   This function contains NULL pointer safety checks and will return
 * immediately if any pointer is invalid.
 * @warning This function leaves the ADC and Timer in a STOPPED state. You must
 * call init_adc() (or start them manually) after this function returns
 * so the ADC is recalibrated with the new clock/resolution settings.
 */
void update_adc(t_adc_params *params, ADC_HandleTypeDef *hadc, TIM_HandleTypeDef *htim, ADC_ChannelConfTypeDef *sConfig)
{
    if (params == NULL || hadc == NULL || htim == NULL)
    {
        return;
    }
    HAL_TIM_Base_Stop(htim);
    HAL_ADC_Stop_DMA(hadc);

    uint32_t offset_val = 0;

    switch (params->resolution)
    {
    case 16:
        hadc->Init.Resolution = ADC_RESOLUTION_16B;
        offset_val = 32768;
        break;
    case 14:
        hadc->Init.Resolution = ADC_RESOLUTION_14B;
        offset_val = 8192;
        break;
    case 12:
        hadc->Init.Resolution = ADC_RESOLUTION_12B;
        offset_val = 2048;
        break;
    case 10:
        hadc->Init.Resolution = ADC_RESOLUTION_10B;
        offset_val = 512;
        break;
    case 8:
        hadc->Init.Resolution = ADC_RESOLUTION_8B;
        offset_val = 128;
        break;
    default:
        hadc->Init.Resolution = ADC_RESOLUTION_16B;
        offset_val = 32768;
        break;
    }

    switch (params->adc_prescaler)
    {
    case 1:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
        break;
    case 2:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV2;
        break;
    case 4:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV4;
        break;
    case 6:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV6;
        break;
    case 8:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV8;
        break;
    case 10:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV10;
        break;
    case 12:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV12;
        break;
    case 16:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV16;
        break;
    case 32:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV32;
        break;
    case 64:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV64;
        break;
    case 128:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV128;
        break;
    case 256:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV256;
        break;
    default:
        hadc->Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV64;
        break; // Safe fallback
    }

    // Re-initialize the ADC with the new, valid macro settings
    if (HAL_ADC_Init(hadc) != HAL_OK)
    {
        Error_Handler();
    }

    // Re-initialize the Channel config

    sConfig->Offset = offset_val;

    if (HAL_ADC_ConfigChannel(hadc, sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    htim->Init.Period = params->timer_arr;
    htim->Init.Prescaler = params->timer_prescaler;

    // Re-initialize the Timer
    if (HAL_TIM_Base_Init(htim) != HAL_OK)
    {
        Error_Handler();
    }
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_msg_t msg;
        // Get the pointer to the next available block in our 3-buffer FIFO
        msg.pData = &d1_input_blocks[current_write_block][0];
        SCB_InvalidateDCache_by_Addr(&adc_dma_buffer[0], DSP_BUFFER_SIZE * sizeof(uint16_t));
        // CPU copies the first half from the DMA buffer into D1 RAM
        memcpy(msg.pData, &adc_dma_buffer[0], DSP_BUFFER_SIZE * sizeof(uint16_t));

        if (trigger_params.mode == TRIGGER_MODE_CONTINOUS)
        {
            if (g_awd_state.rearmed > 0)
            {
                g_awd_state.rearmed--;
            }
            else if(g_awd_state.rearmed == 0)
            {
                g_awd_state.rearmed = -1;
                __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_AWD1);
                __HAL_ADC_ENABLE_IT(&hadc1, ADC_IT_AWD1);
            }
        }

        if (g_awd_state.trigger_detected && (g_awd_state.trigger_index < DSP_BUFFER_SIZE)) {
            msg.trigger_offset = (int32_t)g_awd_state.trigger_index;
            g_awd_state.trigger_detected = 0; // Consumed by the rightful buffer

            if (trigger_params.mode == TRIGGER_MODE_CONTINOUS)
            {
                g_awd_state.rearmed = 2;
            }
        } else {
            msg.trigger_offset = -1;
        }

        // Push the message pointer to the RTOS queue without blocking
        osMessageQueuePut(ADC_dataHandle, &msg, 0, 0);

        // Advance the block index (0 -> 1 -> 2 -> 3 -> 0)
        current_write_block = (current_write_block + 1) % BUFFER_BLOCK_COUNT;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if (hadc->Instance == ADC1)
    {
        adc_msg_t msg;
        // Get the pointer to the next available block in the FIFO
        msg.pData = &d1_input_blocks[current_write_block][0];
        SCB_InvalidateDCache_by_Addr(&adc_dma_buffer[DSP_BUFFER_SIZE], DSP_BUFFER_SIZE * sizeof(uint16_t));
        // CPU copies the first half from the DMA buffer into D1 RAM
        memcpy(msg.pData, &adc_dma_buffer[DSP_BUFFER_SIZE], DSP_BUFFER_SIZE * sizeof(uint16_t));

        if (trigger_params.mode == TRIGGER_MODE_CONTINOUS)
        {
            if (g_awd_state.rearmed > 0)
            {
                g_awd_state.rearmed--;
            }
            else if(g_awd_state.rearmed == 0)
            {
                g_awd_state.rearmed = -1;
                __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_AWD1);
                __HAL_ADC_ENABLE_IT(&hadc1, ADC_IT_AWD1);
            }
        }

        if (g_awd_state.trigger_detected && (g_awd_state.trigger_index >= DSP_BUFFER_SIZE)) {
            msg.trigger_offset = (int32_t)(g_awd_state.trigger_index - DSP_BUFFER_SIZE);
            g_awd_state.trigger_detected = 0; // Consumed by the rightful buffer

            if (trigger_params.mode == TRIGGER_MODE_CONTINOUS)
            {
                g_awd_state.rearmed = 2;
            }
        } else {
            msg.trigger_offset = -1;
        }

        // Push the message pointer to the RTOS queue without blocking
        osMessageQueuePut(ADC_dataHandle, &msg, 0, 0);

        // Advance the block index (0 -> 1 -> 2 -> 3 -> 0)
        current_write_block = (current_write_block + 1) % BUFFER_BLOCK_COUNT;
    }
}