#ifndef COMMON_H_
#define COMMON_H_

#include <inttypes.h>

#define ADC_BUFFER_SIZE         2048
#define BUFFER_BLOCK_COUNT      4

#define DSP_BUFFER_SIZE 1024

typedef struct
{
    volatile uint32_t trigger_index;
    volatile uint8_t trigger_detected;
    // volatile uint8_t rearmed;   // Used to fill buffer after rearmed. Count to 0, then start AWD-Interrupt. Currently not needed, arming happens through seperate command
                                   // Set in Protocol, after reconfiguration, decremented in each buffer-complete Callback until 0, then, AWD-Interrupt is set
} awd_trigger_state_t;

extern volatile awd_trigger_state_t g_awd_state;


typedef struct {
    uint16_t *pData;
    int32_t trigger_offset; // >= 0: Trigger occurred at this sample index in this buffer
                            //   -1: No trigger in this buffer
} adc_msg_t;

extern uint16_t adc_dma_buffer[ADC_BUFFER_SIZE];

extern uint16_t d1_input_blocks[BUFFER_BLOCK_COUNT][DSP_BUFFER_SIZE];
extern volatile uint8_t current_write_block;

#endif /* COMMON_H_ */