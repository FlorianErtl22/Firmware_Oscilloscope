#include "udp_server.h"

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

extern osSemaphoreId_t xDspDataReadySemaphoreHandle;

extern osMessageQueueId_t command_dataHandle;

void create_udp_rx_server(void)
{
    err_t err;
    struct netbuf *rx_buf;
    void *data;
    uint16_t len;
    uint16_t target_port;

    t_protocol prot;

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
                }

                netbuf_delete(rx_buf);
            }
        }
    }
}


void send_udp_data(uint8_t *data, uint16_t len, uint16_t target_port)
{
    // max bytes = 1400, MTU (Maximum Transmission Unit) Ethernet = 1500 bytes
    if (udp_tx_conn == NULL || target_port == 0 || len > MTU_PAYLOAD_ETH)
    {
        return;
    }
    
    struct netbuf *tx_netbuf = netbuf_new();
    if (tx_netbuf != NULL)
    {
        // Lets reference a buffer without copying the data
        netbuf_ref(tx_netbuf, data, len);
        
        // Send it
        netconn_sendto(udp_tx_conn, tx_netbuf, &target_ip, target_port);

        // deleting netbuf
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

void create_udp_tx_server(void)
{
    uint16_t *pDataToTransmit;

    udp_tx_conn = netconn_new(NETCONN_UDP);
    if (udp_tx_conn != NULL)
    {
        // Bind this specific connection to the TX port
        netconn_bind(udp_tx_conn, IP_ADDR_ANY, TARGET_TX_PORT);

        for (;;)
        {
            // Wait forever for the DSP task to push a pointer into the queue
            if (osMessageQueueGet(xDspDataReadySemaphoreHandle, &pDataToTransmit, NULL, osWaitForever) == osOK)
            {
                // Send the chunk. 
                // Adjust the '1024' below to match your actual Ping-Pong half-buffer size
                split_and_send_udp_data((uint8_t *)pDataToTransmit, 1024 * sizeof(uint16_t));
            }
        }
    }
}