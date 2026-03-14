#include "udp_server.h"

#include "app_main.h"
#include "adc_cntrl.h"
#include "communication.h"
#include "protocol.h"
#include "trigger_detection.h"
#include "tim.h"
#include "adc.h"
#include "lwip/api.h"

extern osThreadId_t vTransmitTaskHandle;

struct netconn *udp_conn = NULL;
ip_addr_t target_ip;
u16_t target_port = 0;

void create_udp_server()
{
    err_t err;
    struct netbuf *rx_buf;
    void *data;
    u16_t len;

    t_protocol prot;

    udp_conn = netconn_new(NETCONN_UDP);
    if (udp_conn != NULL)
    {
        netconn_bind(udp_conn, IP_ADDR_ANY, 5000);

        for (;;)
        {
            err = netconn_recv(udp_conn, &rx_buf);
            if (err == ERR_OK)
            {
                target_ip = *netbuf_fromaddr(rx_buf);
                target_port = netbuf_fromport(rx_buf);

                // Extract the payload
                netbuf_data(rx_buf, &data, &len);
                uint8_t *payload = (uint8_t *)data;

                if ((len > 0) && (len <= 6))
                {
                    assign_command_message(payload, &prot);
                    process_command(&prot);
                }
                netbuf_delete(rx_buf);
            }
        }
    }
}

void send_udp_data(uint8_t *data, uint16_t len)
{
    // max bytes = 1400, MTU (Maximum Transmission Unit) Ethernet = 1500 bytes
    if (udp_conn == NULL || target_port == 0 || len > MTU_PAYLOAD_ETH)
    {
        return;
    }

    struct netbuf *tx_netbuf = netbuf_new();
    if (tx_netbuf != NULL)
    {

        // --- THE MAGIC HAPPENS HERE ---
        // Do NOT allocate. Do NOT memcpy.
        // Just tell the envelope to point directly to your ADC memory address.
        netbuf_ref(tx_netbuf, data, len);

        // Send it
        netconn_sendto(udp_conn, tx_netbuf, &target_ip, target_port);

        // Delete the envelope (this does NOT delete your ADC data,
        // it only deletes the LwIP metadata struct)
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
        send_udp_data(data + offset, chunk_size);

        // Move the offset forward
        offset += chunk_size;
        osDelay(1);
    }
}