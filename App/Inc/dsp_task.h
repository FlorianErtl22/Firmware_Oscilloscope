#ifndef DSP_TASK_H_
#define DSP_TASK_H_

#include <inttypes.h>

typedef enum {
    DSP_UNPACK_BUFFERS = 0,
    DSP_RUN_DSP,
    DSP_SEND_BUF,
} dsp_state_t;

void stitch_waveform(uint32_t start_index, uint16_t *older_buf, uint16_t *newer_buf, uint16_t *dest_buf);

#endif /* DSP_TASK_H_ */