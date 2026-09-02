/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_main.h"
#include <string.h>
#include "adc_cntrl.h"
#include "communication.h"
#include "protocol.h"
#include "trigger_detection.h"
#include "tim.h"
#include "adc.h"
#include "udp_server.h"
#include "dsp_task.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern uint16_t dsp_buf_out[2][DSP_BUFFER_SIZE];
extern uint16_t dsp_buf_in[DSP_BUFFER_SIZE];
/* USER CODE END Variables */
/* Definitions for vUdpRxTask */
osThreadId_t vUdpRxTaskHandle;
const osThreadAttr_t vUdpRxTask_attributes = {
  .name = "vUdpRxTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for vUdpTxTask */
osThreadId_t vUdpTxTaskHandle;
const osThreadAttr_t vUdpTxTask_attributes = {
  .name = "vUdpTxTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for vDSPTask */
osThreadId_t vDSPTaskHandle;
const osThreadAttr_t vDSPTask_attributes = {
  .name = "vDSPTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for vManTask */
osThreadId_t vManTaskHandle;
const osThreadAttr_t vManTask_attributes = {
  .name = "vManTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for ADC_data */
osMessageQueueId_t ADC_dataHandle;
const osMessageQueueAttr_t ADC_data_attributes = {
  .name = "ADC_data"
};
/* Definitions for DSP_data */
osMessageQueueId_t DSP_dataHandle;
const osMessageQueueAttr_t DSP_data_attributes = {
  .name = "DSP_data"
};
/* Definitions for command_data */
osMessageQueueId_t command_dataHandle;
const osMessageQueueAttr_t command_data_attributes = {
  .name = "command_data"
};
/* Definitions for xRxDataReadySemaphore */
osSemaphoreId_t xRxDataReadySemaphoreHandle;
const osSemaphoreAttr_t xRxDataReadySemaphore_attributes = {
  .name = "xRxDataReadySemaphore"
};
/* Definitions for xDspDataReadySemaphore */
osSemaphoreId_t xDspDataReadySemaphoreHandle;
const osSemaphoreAttr_t xDspDataReadySemaphore_attributes = {
  .name = "xDspDataReadySemaphore"
};
/* Definitions for xTriggerSemaphore */
osSemaphoreId_t xTriggerSemaphoreHandle;
const osSemaphoreAttr_t xTriggerSemaphore_attributes = {
  .name = "xTriggerSemaphore"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void UDP_rx_task(void *argument);
void UDP_tx_task(void *argument);
void DSP_Task(void *argument);
void Man_Task(void *argument);

extern void MX_LWIP_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of xRxDataReadySemaphore */
  xRxDataReadySemaphoreHandle = osSemaphoreNew(1, 0, &xRxDataReadySemaphore_attributes);

  /* creation of xDspDataReadySemaphore */
  xDspDataReadySemaphoreHandle = osSemaphoreNew(1, 0, &xDspDataReadySemaphore_attributes);

  /* creation of xTriggerSemaphore */
  xTriggerSemaphoreHandle = osSemaphoreNew(1, 0, &xTriggerSemaphore_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
	/* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of ADC_data */
  ADC_dataHandle = osMessageQueueNew (2, sizeof(uint32_t), &ADC_data_attributes);

  /* creation of DSP_data */
  DSP_dataHandle = osMessageQueueNew (2, sizeof(uint32_t), &DSP_data_attributes);

  /* creation of command_data */
  command_dataHandle = osMessageQueueNew (30, 6, &command_data_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of vUdpRxTask */
  vUdpRxTaskHandle = osThreadNew(UDP_rx_task, NULL, &vUdpRxTask_attributes);

  /* creation of vUdpTxTask */
  vUdpTxTaskHandle = osThreadNew(UDP_tx_task, NULL, &vUdpTxTask_attributes);

  /* creation of vDSPTask */
  vDSPTaskHandle = osThreadNew(DSP_Task, NULL, &vDSPTask_attributes);

  /* creation of vManTask */
  vManTaskHandle = osThreadNew(Man_Task, NULL, &vManTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
	/* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_UDP_rx_task */
/**
 * @brief  Function implementing the vUdpRxTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_UDP_rx_task */
void UDP_rx_task(void *argument)
{
  /* init code for LWIP */
  MX_LWIP_Init();
  /* USER CODE BEGIN UDP_rx_task */
	// allready posseses and infinite loop
	create_udp_rx_server();
	/* Infinite loop */
	for (;;)
	{
		osDelay(10);
	}
  /* USER CODE END UDP_rx_task */
}

/* USER CODE BEGIN Header_UDP_tx_task */
/**
 * @brief  Function implementing the vUdpRxTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_UDP_tx_task */
void UDP_tx_task(void *argument)
{
  /* USER CODE BEGIN UDP_tx_task */
	osDelay(2000);
	create_udp_tx_server();
	for (;;)
	{
		osDelay(1);
	}
  /* USER CODE END UDP_tx_task */
}

/* USER CODE BEGIN Header_DSP_Task */
/**
 * @brief Function implementing the vDSPTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_DSP_Task */
void DSP_Task(void *argument)
{
  /* USER CODE BEGIN DSP_Task */
	uint16_t *before_buffer = NULL;
	uint16_t *current_buffer = NULL;
	uint16_t *incoming_ptr = NULL;

	dsp_state_t dsp_state = DSP_UNPACK_BUFFERS;

	uint16_t* send_buffer = NULL;
	uint8_t send_buffer_cnt = 0;
	/* Infinite loop */
	for (;;)
	{
		switch (dsp_state)
		{
		case DSP_UNPACK_BUFFERS:
			if (osMessageQueueGet(ADC_dataHandle, &incoming_ptr, NULL, osWaitForever) == osOK)
			{
				// Shift the pipeline
				before_buffer = current_buffer;
				current_buffer = incoming_ptr;

				// Check if the hardware Watchdog caught a trigger and the pipeline is filled
				if (before_buffer != NULL){
					if ((osSemaphoreAcquire(xTriggerSemaphoreHandle, 0) == osOK) && (before_buffer != NULL))
					{
						uint32_t trigger_idx = com_params.trigger_index;
						uint32_t pre_trigger = trigger_params.pre_trigger_samples;

						int local_trigger = trigger_idx % DSP_BUFFER_SIZE;
						int start_idx = local_trigger - pre_trigger;

						if (start_idx < 0)
						{
							// CASE A: The window reaches backward into before_buffer
							// Translate the negative index into an absolute index
							uint32_t start_in_older = DSP_BUFFER_SIZE + start_idx;

							stitch_waveform(start_in_older, before_buffer, current_buffer, dsp_buf_in);

							dsp_state = DSP_RUN_DSP;
						}
						else
						{
							// CASE B: The window spills over into the future
							uint16_t *future_buffer = NULL;

							// Safely suspend the task and wait for the DMA to finish the 3rd block
							if (osMessageQueueGet(ADC_dataHandle, &future_buffer, NULL, osWaitForever) == osOK)
							{
								stitch_waveform(start_idx, current_buffer, future_buffer, dsp_buf_in);

								// We consumed a new block from the queue, so we MUST shift
								// the pipeline again to maintain chronological reality!
								before_buffer = current_buffer;
								current_buffer = future_buffer;

								dsp_state = DSP_RUN_DSP;
							}
						}
					}
					}
			}
			break;

		case DSP_RUN_DSP:
			/* code */
			// Selection Instance for FIR-Filters and/or FFT Filter necessary
			// set one
			memcpy(&(dsp_buf_out[send_buffer_cnt][0]), dsp_buf_in, DSP_BUFFER_SIZE * sizeof(uint16_t));
			send_buffer = &(dsp_buf_out[send_buffer_cnt][0]);
			send_buffer_cnt = (send_buffer_cnt + 1) % 2;
			dsp_state = DSP_SEND_BUF;

			break;

		case DSP_SEND_BUF:
			/* code */
			osMessageQueuePut(DSP_dataHandle, &send_buffer, 0, 0);
			dsp_state = DSP_UNPACK_BUFFERS;
			break;
			
		default:
			dsp_state = DSP_UNPACK_BUFFERS;
			break;
		}
	}
  /* USER CODE END DSP_Task */
}

/* USER CODE BEGIN Header_Man_Task */
uint32_t command_rcvd_man_task = 0;
/**
 * @brief Function implementing the vManTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_Man_Task */
void Man_Task(void *argument)
{
  /* USER CODE BEGIN Man_Task */
	uint8_t raw_msg[6];
	t_protocol incoming_cmd;

	/* Infinite loop */
	for (;;)
	{
		// Wait forever for 6 bytes to arrive
		if (osMessageQueueGet(command_dataHandle, raw_msg, NULL, osWaitForever) == osOK)
		{
			// Map the raw bytes into the struct
			command_rcvd_man_task++;
			assign_command_message(raw_msg, &incoming_cmd);

			// Execute the command
			process_command(&incoming_cmd);
		}
	}
  /* USER CODE END Man_Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

