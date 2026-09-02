#include "udp_server.h"
#include <string.h>

#include "app_main.h"
#include "adc_cntrl.h"
#include "communication.h"
#include "protocol.h"
#include "trigger_detection.h"
#include "tim.h"
#include "adc.h"
#include "lwip/api.h"

#define TARGET_RX_PORT (5000U)
#define TARGET_TX_PORT (5001U)

struct netconn *udp_rx_conn = NULL;
struct netconn *udp_tx_conn = NULL;
ip_addr_t target_ip;

volatile uint32_t commands_recieved_cnt = 0;

extern osMessageQueueId_t DSP_dataHandle;

extern osMessageQueueId_t command_dataHandle;

void create_udp_rx_server(void)
{
    err_t err;
    struct netbuf *rx_buf;
    void *data;
    uint16_t len;
    uint16_t target_port;

    udp_rx_conn = netconn_new(NETCONN_UDP);
    if (udp_rx_conn != NULL)
    {
        netconn_bind(udp_rx_conn, IP_ADDR_ANY, TARGET_RX_PORT);

        for (;;)
        {
            err = netconn_recv(udp_rx_conn, &rx_buf);
            if (err == ERR_OK)
            {
                target_ip = *netbuf_fromaddr(rx_buf);
                target_port = netbuf_fromport(rx_buf);

                // Extract the payload
                netbuf_data(rx_buf, &data, &len);
                uint8_t *payload = (uint8_t *)data;
                
                uint16_t offset = 0;

                // Slice and pass the raw bytes
                while ((len - offset) >= 6)
                {
                    // Pass the pointer to the start of the 6-byte chunk
                    // FreeRTOS will copy exactly 6 bytes into the queue
                    osMessageQueuePut(command_dataHandle, &payload[offset], 0, 0);
                    offset += 6;
                    commands_recieved_cnt++;
                }

                netbuf_delete(rx_buf);
            }
        }
    }
}


void send_udp_data(uint8_t *data, uint16_t len, uint16_t target_port)
{
    // max Payload bytes = 1500, MTU Ethernet = 1500 bytes
    if (udp_tx_conn == NULL || target_port == 0 || len > MTU_PAYLOAD_ETH)
    {
        return;
    }
    
    // Safety check: ensure target_ip isn't 0.0.0.0
    if (ip_addr_isany(&target_ip)) 
    {
        return;
    }

    int8_t res = 0;
    struct netbuf *tx_netbuf = netbuf_new();
    
    if (tx_netbuf != NULL)
    {
        // 1. ALLOCATE: Pull memory from the safe SRAM2 LwIP Heap
        // if (netbuf_alloc(tx_netbuf, len) != ERR_OK) 
        // {
        //     netbuf_delete(tx_netbuf);
        //     return;
        // }

        // 2. COPY: Move the data out of DTCMRAM and into the SRAM2 buffer
        void *payload_ptr;
        uint16_t actual_len;
        // netbuf_data(tx_netbuf, &payload_ptr, &actual_len);
        // memcpy(payload_ptr, data, len);
        netbuf_ref(tx_netbuf, data, len);

        // 3. SEND: The hardware DMA safely reads the SRAM2 buffer
        res = netconn_sendto(udp_tx_conn, tx_netbuf, &target_ip, target_port);

        // 4. CLEANUP: Free the SRAM2 block for the next transmission
        netbuf_delete(tx_netbuf);
    }
}

void split_and_send_udp_data(uint8_t *data, uint16_t len)
{
    uint16_t offset = 0;
    
    // Keep looping until all the bytes are sent
    while (offset < len)
    {
        // If the remaining bytes are larger than MTU, send MTU.
        // Otherwise, send exactly what is left.
        uint16_t remaining_bytes = len - offset;
        uint16_t chunk_size;
        
        if (remaining_bytes > MTU_PAYLOAD_ETH)
        {
            chunk_size = MTU_PAYLOAD_ETH;
        }
        else
        {
            chunk_size = remaining_bytes;
        }
        
        // Send the chunk using pointer arithmetic (data + offset)
        send_udp_data(data + offset, chunk_size, TARGET_TX_PORT);
        
        // Move the offset forward
        offset += chunk_size;
    }
}

// uint8_t dummy_data[48]__attribute__((section(".RAM_D2")));


void create_udp_tx_server(void)
{
    
    udp_tx_conn = netconn_new(NETCONN_UDP);
    
    uint16_t *pDataToTransmit;
    // fill dummy buffer
    // for (size_t i = 0; i < 48; i++)
    // {
        //     dummy_data[i] = i;
    // }
    
    // set IP address for testing
    IP_ADDR4(&target_ip, 192, 168, 1, 10);

    if (udp_tx_conn != NULL)
    {
        // Bind this specific connection to the TX port
        netconn_bind(udp_tx_conn, IP_ADDR_ANY, 0);

        for (;;)
        {
            // Testdata
            // split_and_send_udp_data(dummy_data, 48);
            // osDelay(5000);
            // Wait forever for the DSP task to push a pointer into the queue
            if (osMessageQueueGet(DSP_dataHandle, &pDataToTransmit, NULL, osWaitForever) == osOK)
            {
                // Send the chunk. 
                // Adjust the '1024' below to match your actual Ping-Pong half-buffer size
                SCB_CleanDCache_by_Addr((uint32_t *)pDataToTransmit, 2048);
                split_and_send_udp_data((uint8_t *)pDataToTransmit, 1024 * sizeof(uint16_t));
            }
        }
    }
}