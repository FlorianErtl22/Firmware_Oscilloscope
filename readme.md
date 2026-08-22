# Readme

## To Do

- [ ] Test Connections
- [ ] Implement trigger start/stop logic
- [ ] Test Data

## In Progress

## Done

## Ethernet

* CubeMX creates MPU init wrong --> Overwrite with manual config
* LWiP needs to select heap_4.c
* Under LWIP/Target/ethernetif.c set MAC address as static
* ethernet descriptiors CubeMX/ETH/... must match with linker file (STM32H743XX_FLASH.ld)
* Heap-Buffer for LWIP cant be cachable etc. --> MPU! 
