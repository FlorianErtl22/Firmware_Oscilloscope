for (;;)
  {
    // Wait forever for Python to send 0x02
    osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);

    // Eat any stale semaphore tokens from previous runs
    while (osSemaphoreAcquire(xDataReadySemaphoreHandle, 0) == osOK)
    {
    }

    // Free-Run vs Triggered Capture
    if (trigger_params.type == TRIGGER_NONE)
    {
      // Free-Run: Kill watchdogs and instantly transmit
      __HAL_ADC_DISABLE_IT(&hadc1, ADC_IT_AWD1);
      __HAL_ADC_DISABLE_IT(&hadc1, ADC_IT_AWD2);
      tx_data();
    }
    else
    {
      // Triggered: Arm the hardware Watchdog
      __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_AWD1);
      __HAL_ADC_ENABLE_IT(&hadc1, ADC_IT_AWD1);

      // Wait up to 3000ms for the hardware to fire the semaphore
      osStatus_t status = osSemaphoreAcquire(xDataReadySemaphoreHandle, 3000);

      if (status == osOK)
      {
        // --- REAL TRIGGER ---
        uint32_t start_index = (com_params.trigger_index + TX_BUFFER_SIZE - trigger_params.pre_trigger_samples) % TX_BUFFER_SIZE;
        uint32_t elements_part1 = TX_BUFFER_SIZE - start_index;
        uint32_t elements_part2 = start_index;

        if (elements_part1 > 0)
        {
          // HAL_UART_Transmit(&huart3, (uint8_t *)&tx_buf[start_index], (elements_part1 * sizeof(uint16_t)), 10000);
          split_and_send_udp_data((uint8_t *)&tx_buf[start_index], (elements_part1 * sizeof(uint16_t)));
        }
        if (elements_part2 > 0)
        {
          split_and_send_udp_data((uint8_t *)&tx_buf[0], (elements_part2 * sizeof(uint16_t)));
        }
      }
      else
      {
        // --- 3-SECOND TIMEOUT ---
        HAL_TIM_Base_Stop_IT(&htim4);
        __HAL_ADC_DISABLE_IT(&hadc1, ADC_IT_AWD1);
        __HAL_ADC_DISABLE_IT(&hadc1, ADC_IT_AWD2);
        tx_data();
      }
    }

    // Clear Overrun flag and restart hardware
    __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR);
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)tx_buf, TX_BUFFER_SIZE);
    HAL_TIM_Base_Start(&htim3);
  }