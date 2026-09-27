#ifndef DSP_CNTRL_H_
#define DSP_CNTRL_H_

#include <stdio.h>
#include <stdint.h>
#include "common.h"

#define FILTER_LENGTH 32

typedef struct {
    float filter_coefficients[FILTER_LENGTH];
    uint32_t fir_active;
    uint32_t fft_active;
} t_dsp_cntrl;

void init_dsp(t_dsp_cntrl *dsp_cntrl);

int do_dsp(t_dsp_cntrl * dsp_cntrl, uint16_t* input_buf, uint16_t* output_buf);

extern t_dsp_cntrl dsp_cntrl;

#endif /* DSP_CNTRL_H_ */