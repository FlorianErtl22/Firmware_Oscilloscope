#include "communication.h"

uint8_t  rx_buf[RX_BUFFER_SIZE] __attribute__((section(".RAM_D2")));

t_com_params com_params;