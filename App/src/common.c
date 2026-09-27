#include "common.h"
#include <stdio.h>

volatile awd_trigger_state_t g_awd_state = {0};

// Buffer which is given to the ADC. ADC_BUFFER_SIZE is 2*DSP_BUFFER_SIZE. At Buffer half-full and full, the affected regions are transferred into the d1_input_blocks fifo 
uint16_t adc_dma_buffer[ADC_BUFFER_SIZE]__attribute__((section(".RAM_D2"))) __attribute__((aligned(32)));

// FIFO-Buffer for ADC-Samples.
uint16_t d1_input_blocks[BUFFER_BLOCK_COUNT][DSP_BUFFER_SIZE] __attribute__((section(".RAM_D1"))) __attribute__((aligned(32)));
// index of the curren d1_input_block
volatile uint8_t current_write_block = 0;

// Buffer in which the section (before and after trigger) is copied/stitched into
uint16_t dsp_buf_in[DSP_BUFFER_SIZE] __attribute__((section(".RAM_D1"))) __attribute__((aligned(32)));

// buffer, which is given to LWiP for sending to the PC/Output of DSP
uint16_t dsp_buf_out[2][DSP_BUFFER_SIZE] __attribute__((section(".RAM_D2"))) __attribute__((aligned(32)));