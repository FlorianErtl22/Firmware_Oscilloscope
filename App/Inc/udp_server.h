#ifndef UDP_SERVER_H_
#define UDP_SERVER_H_

#include <inttypes.h>


#define MTU_PAYLOAD_ETH 1400

void create_udp_server();

void send_udp_data(uint8_t *data, uint16_t len);

void split_and_send_udp_data(uint8_t *data, uint16_t len);

#endif /* UDP_SERVER_H_ */

