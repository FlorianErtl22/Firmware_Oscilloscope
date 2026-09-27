/*
*	protocol.c
*
*
*/
#include <string.h> // for memcpy

#include "adc.h"
#include "tim.h"
#include "main.h"

#include "protocol.h"
#include "communication.h"
#include "adc_cntrl.h"
#include "trigger_detection.h"
#include "udp_server.h"
#include "dsp_cntrl.h"

#include "cmsis_os.h"

#define MAX_VALID_ID (sizeof(parameter_map) / sizeof(parameter_map[0]) - 1)

void assign_command_message(uint8_t *buffer, t_protocol *prot)
{
	prot->command = buffer[0];
	prot->command_id = buffer[1];
	prot->param.bytes[0] = buffer[2];
	prot->param.bytes[1] = buffer[3];
	prot->param.bytes[2] = buffer[4];
	prot->param.bytes[3] = buffer[5];
}

static void *const parameter_map[] = {
	[0x01] = &adc_params.amplitude,
	[0x02] = &adc_params.resolution,
	[0x03] = &adc_params.number_of_samples,
	[0x04] = &adc_params.adc_prescaler,
	[0x05] = &adc_params.timer_prescaler,
	[0x06] = &adc_params.timer_arr,

	[0x11] = &trigger_params.type,
	[0x12] = &trigger_params.mode,
	[0x13] = &trigger_params.max_threshold,
	[0x14] = &trigger_params.low_threshold,
	[0x15] = &trigger_params.pre_trigger_samples,
	[0x16] = &trigger_params.post_trigger_samples,

	[0x20]= &dsp_cntrl.fir_active,
	[0x21]= &dsp_cntrl.fft_active,
	 
	[0x22] = &dsp_cntrl.filter_coefficients[0],
    [0x23] = &dsp_cntrl.filter_coefficients[1],
    [0x24] = &dsp_cntrl.filter_coefficients[2],
    [0x25] = &dsp_cntrl.filter_coefficients[3],
    [0x26] = &dsp_cntrl.filter_coefficients[4],
    [0x27] = &dsp_cntrl.filter_coefficients[5],
    [0x28] = &dsp_cntrl.filter_coefficients[6],
    [0x29] = &dsp_cntrl.filter_coefficients[7],
    [0x2A] = &dsp_cntrl.filter_coefficients[8],
    [0x2B] = &dsp_cntrl.filter_coefficients[9],
    [0x2C] = &dsp_cntrl.filter_coefficients[10],
    [0x2D] = &dsp_cntrl.filter_coefficients[11],
    [0x2E] = &dsp_cntrl.filter_coefficients[12],
    [0x2F] = &dsp_cntrl.filter_coefficients[13],
    [0x30] = &dsp_cntrl.filter_coefficients[14],
    [0x31] = &dsp_cntrl.filter_coefficients[15],
    [0x32] = &dsp_cntrl.filter_coefficients[16],
    [0x33] = &dsp_cntrl.filter_coefficients[17],
    [0x34] = &dsp_cntrl.filter_coefficients[18],
    [0x35] = &dsp_cntrl.filter_coefficients[19],
    [0x36] = &dsp_cntrl.filter_coefficients[20],
    [0x37] = &dsp_cntrl.filter_coefficients[21],
    [0x38] = &dsp_cntrl.filter_coefficients[22],
    [0x39] = &dsp_cntrl.filter_coefficients[23],
    [0x3A] = &dsp_cntrl.filter_coefficients[24],
    [0x3B] = &dsp_cntrl.filter_coefficients[25],
    [0x3C] = &dsp_cntrl.filter_coefficients[26],
    [0x3D] = &dsp_cntrl.filter_coefficients[27],
    [0x3E] = &dsp_cntrl.filter_coefficients[28],
    [0x3F] = &dsp_cntrl.filter_coefficients[29],
    [0x40] = &dsp_cntrl.filter_coefficients[30],
    [0x41] = &dsp_cntrl.filter_coefficients[31],
};

uint32_t set_commands = 0; 
uint32_t run_config_commands = 0; 

void process_command(t_protocol *prot)
{
	switch (prot->command)
	{
	// set
	case 0x01:
		// check if id is valid to not write to the wrong memory address
		if (prot->command_id <= MAX_VALID_ID && parameter_map[prot->command_id] != NULL)
		{
			memcpy(parameter_map[prot->command_id], &(prot->param), 4);
			set_commands++;
		}
		break;

	// run
	case 0x02:
		__HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_AWD1);
        __HAL_ADC_ENABLE_IT(&hadc1, ADC_IT_AWD1);
		break;

	// run config
	case 0x03:
		HAL_TIM_Base_Stop(&htim3);
		HAL_ADC_Stop_DMA(&hadc1);

		update_adc(&adc_params, &hadc1, &htim3, &sConfig_adc1);
		set_trigger_params(&trigger_params, &hadc1, &AnalogWDGConfig_adc1);
		init_adc(&hadc1, &htim3, adc_dma_buffer, ADC_BUFFER_SIZE);
		run_config_commands++;
		break;

	default:
		break;
	}
}
