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

#include "cmsis_os.h"

// extern osThreadId_t vADCTaskHandle;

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
};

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
		}
		break;

	// run
	case 0x02:
		// osThreadFlagsSet(vADCTaskHandle, 0x01);
		break;

	// run config
	case 0x03:
		HAL_TIM_Base_Stop(&htim3);
		HAL_ADC_Stop_DMA(&hadc1);

		update_adc(&adc_params, &hadc1, &htim3, &sConfig_adc1);
		set_trigger_params(&trigger_params, &hadc1, &AnalogWDGConfig_adc1);
		init_adc(&hadc1, &htim3, adc_dma_buffer, ADC_BUFFER_SIZE);
		break;

	default:
		break;
	}
}
