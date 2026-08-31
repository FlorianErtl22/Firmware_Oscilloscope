#include "app_main.h"

#include "stm32h7xx_hal.h"
#include "adc.h"
#include "tim.h"

#include <stdbool.h>

#include "protocol.h"
#include "adc_cntrl.h"
#include "communication.h"


void App_Init(void)
{
	init_adc(&hadc1, &htim3, adc_dma_buffer, ADC_BUFFER_SIZE);
	printf("Initialized ADC, Hello World! \r\n");
}
