# Readme

## To Do

- [ ] Test Connections
- [ ] Implement trigger start/stop logic
- [ ] Test Data

## In Progress

## Done

## STM32H7 Ethernet 

### LwIP Bring-up Checklist

#### 1. MPU & Cache Execution Order (Critical)

* **The Issue:** CubeMX generates the MPU initialization poorly and turns on the Data Cache too early.
* **The Rule:** Both the LwIP Heap (SRAM2) and Ethernet Descriptors (SRAM3) must be Non-Cacheable and **Shareable** via the MPU[cite: 1].
* **The Sequence:** Do not just overwrite the MPU settings. Execute a safe cache restart in `main.c` to prevent speculative memory corruption:
  1. `SCB_DisableDCache()`
  2. Apply custom MPU configuration
  3. `SCB_CleanInvalidateDCache()`
  4. `SCB_EnableDCache()`

#### 2. FreeRTOS Constraints

* **The Issue:** LwIP requires dynamic memory allocation for mailboxes and semaphores.
* **The Rule:** Must select `heap_4` (or `heap_3` / `heap_5`) in FreeRTOS. `heap_1` prohibits memory freeing and will instantly crash the network stack.
* **The Interrupt:** The Ethernet Global Interrupt preemption priority in the NVIC must be set to **5** (or whatever the FreeRTOS config defines as a safe API call priority)[cite: 1]. A priority of 0 causes a fatal RTOS assert.

#### 3. Memory Routing & The Linker Script

* **The Issue:** GCC will place network buffers in DTCMRAM (which the Ethernet DMA cannot reach) unless explicitly forced elsewhere.
* **The Linker (`.ld`):** The `RAM_D2` block must be split into strictly isolated boundaries for User Data, LwIP Heap, and ETH Descriptors to prevent the compiler from overlapping them.
* **The Hardware Sync:** The addresses in CubeMX (*First Rx Descriptor*, *First Tx Descriptor*, and *Rx Buffers Address*) must perfectly match the `ABSOLUTE()` addresses defined in the linker script (e.g., `0x30040000`, `0x30040100`, `0x30040200`)[cite: 1].

#### 4. CubeMX Code Wipe Traps

* **LwIP Heap Pointer:** The heap must be mapped to SRAM2. Ensure `LWIP_RAM_HEAP_POINTER` is explicitly set to `0x30020000` in CubeMX (or protected in `lwipopts.h`)[cite: 1].
* **RX Pool Pragma:** Inside `LWIP/Target/ethernetif.c`, the `memp_memory_RX_POOL_base` array must have the `__attribute__((section(".Rx_PoolSection")))` tag[cite: 1]. **CubeMX often deletes this during regeneration**, breaking the RX path. Always ensure this is safely inside a `/* USER CODE */` block.

### Ethernet TX

* Place TX-Buffers in correct memory region (__attribute__((section(".RAM_D2")));)


## Clock Routing
 
* Changing HSE/External Oscillator to 8 MHz
