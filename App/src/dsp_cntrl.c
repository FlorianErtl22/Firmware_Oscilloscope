#include "dsp_cntrl.h"
#include <inttypes.h>
#include <math.h>
#include <string.h>
#include "arm_math.h"
#include "debug_pins.h"

t_dsp_cntrl dsp_cntrl;

// DTCM RAM for zero-wait-state core access
float32_t f_input_buf[DSP_BUFFER_SIZE]   __attribute__((section(".DTCMRAM"), aligned(32)));
float32_t f_middle_buf[DSP_BUFFER_SIZE]  __attribute__((section(".DTCMRAM"), aligned(32)));
float32_t f_output_buf[DSP_BUFFER_SIZE]  __attribute__((section(".DTCMRAM"), aligned(32)));

float32_t firStateF32[DSP_BUFFER_SIZE + FILTER_LENGTH - 1] __attribute__((section(".DTCMRAM"), aligned(32)));

static arm_fir_instance_f32 fir_inst;
static arm_rfft_fast_instance_f32 rfft_inst;

void init_dsp(t_dsp_cntrl *dsp_cntrl)
{
    arm_fir_init_f32(&fir_inst, FILTER_LENGTH, dsp_cntrl->filter_coefficients, firStateF32, DSP_BUFFER_SIZE);
    arm_rfft_fast_init_f32(&rfft_inst, DSP_BUFFER_SIZE);
}

void convert_uint16_to_float32(const uint16_t *src, float32_t *dst, uint32_t len)
{
    const float32_t inv_scale = 1.0f / 32768.0f;
    const float32_t offset = 32768.0f;

    for (uint32_t i = 0; i < len; i++) {
        dst[i] = ((float32_t)src[i] - offset) * inv_scale;
    }
}

void convert_float32_to_uint16(const float32_t *src, uint16_t *dst, uint32_t len)
{
    const float32_t scale = 32768.0f;
    const float32_t offset = 32768.5f;

    for (uint32_t i = 0; i < len; i++) {
        int32_t ival = (int32_t)((src[i] * scale) + offset);
        dst[i] = (uint16_t)__USAT(ival, 16);
    }
}

int do_dsp(t_dsp_cntrl *dsp_cntrl, uint16_t *input_buf, uint16_t *output_buf)
{
    if (!dsp_cntrl || !input_buf || !output_buf) return -1;

    if (!dsp_cntrl->fir_active && !dsp_cntrl->fft_active) {
        debug_d70_set();
        memcpy(output_buf, input_buf, DSP_BUFFER_SIZE * sizeof(uint16_t));
        debug_d70_clr();
        return 0;
    }

    debug_d70_set();
    convert_uint16_to_float32(input_buf, f_input_buf, DSP_BUFFER_SIZE);
    debug_d70_clr();
     
    float32_t *fir_out = dsp_cntrl->fft_active ? f_middle_buf : f_output_buf;

    if (dsp_cntrl->fir_active) {
        arm_fir_f32(&fir_inst, f_input_buf, fir_out, DSP_BUFFER_SIZE);
    } else if (dsp_cntrl->fft_active) {
        memcpy(fir_out, f_input_buf, DSP_BUFFER_SIZE * sizeof(float32_t));
    }

    if (dsp_cntrl->fft_active) {
        arm_rfft_fast_f32(&rfft_inst, fir_out, f_output_buf, 0);

        // 1. Unpack CMSIS RFFT format:
        // f_output_buf[0] = DC, f_output_buf[1] = Nyquist
        // Normalize FFT gain by 2 / N for AC bins, 1 / N for DC/Nyquist
        const float32_t norm_ac = 2.0f / (float32_t)DSP_BUFFER_SIZE;
        const float32_t norm_dc = 1.0f / (float32_t)DSP_BUFFER_SIZE;

        f_middle_buf[0] = fabsf(f_output_buf[0]) * norm_dc; // Bin 0 (DC)
        f_middle_buf[DSP_BUFFER_SIZE / 2] = fabsf(f_output_buf[1]) * norm_dc; // Bin N/2 (Nyquist)

        // Compute complex magnitudes for bins 1 to (N/2 - 1)
        arm_cmplx_mag_f32(&f_output_buf[2], &f_middle_buf[1], (DSP_BUFFER_SIZE / 2) - 1);

        // Scale AC bins
        for (uint32_t i = 1; i < DSP_BUFFER_SIZE / 2; i++) {
            f_middle_buf[i] *= norm_ac;
        }

        // 2. Pack lower half (DC to Nyquist - 1)
        for (uint32_t i = 0; i < DSP_BUFFER_SIZE / 2; i++) {
            output_buf[i] = (uint16_t)__USAT((int32_t)(f_middle_buf[i] * 65535.0f), 16);
        }

        // 3. Mirror upper half: bin k mirrors bin (N - k)
        // Correct boundary: i = N/2 takes Nyquist, remaining mirror bins 1..(N/2 - 1)
        output_buf[DSP_BUFFER_SIZE / 2] = (uint16_t)__USAT((int32_t)(f_middle_buf[DSP_BUFFER_SIZE / 2] * 65535.0f), 16);
        for (uint32_t i = (DSP_BUFFER_SIZE / 2) + 1; i < DSP_BUFFER_SIZE; i++) {
            output_buf[i] = (uint16_t)__USAT((int32_t)(f_middle_buf[DSP_BUFFER_SIZE - i] * 65535.0f), 16);
        }
    } else { 
        debug_d70_set();
        convert_float32_to_uint16(f_output_buf, output_buf, DSP_BUFFER_SIZE);
        debug_d70_clr();
    }

    return 0;
}