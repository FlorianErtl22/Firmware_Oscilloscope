#include "dsp_task.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h> // For memcpy
#include "cmsis_os2.h"
#include "stm32h7xx_hal.h"
#include "stm32h7xx_hal_adc.h"
#include "adc_cntrl.h"

extern osMessageQueueId_t ADC_dataHandle;

uint16_t d1_input_blocks[BUFFER_BLOCK_COUNT][DSP_BUFFER_SIZE] __attribute__((section(".RAM_D1")));
volatile uint8_t current_write_block = 0;

uint16_t dsp_buf_in[DSP_BUFFER_SIZE] __attribute__((section(".RAM_D1"))) __attribute__((aligned(32)));

uint16_t dsp_buf_out[2][DSP_BUFFER_SIZE] __attribute__((section(".RAM_D2"))) __attribute__((aligned(32)));

volatile uint16_t *current_buffer = NULL;
volatile uint16_t *before_buffer = NULL;

void stitch_waveform(uint32_t start_index, uint16_t *older_buf, uint16_t *newer_buf, uint16_t *dest_buf)
{
    // How many samples we need from the first block
    uint32_t samples_from_older = DSP_BUFFER_SIZE - start_index;
    
    // How many samples we need from the second block
    uint32_t samples_from_newer = start_index; 
    
    // 1. Copy the tail end of the older buffer
    memcpy(dest_buf, &older_buf[start_index], samples_from_older * sizeof(uint16_t));
    
    // 2. Copy the beginning of the newer buffer
    memcpy(&dest_buf[samples_from_older], &newer_buf[0], samples_from_newer * sizeof(uint16_t));
}