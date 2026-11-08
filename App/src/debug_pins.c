#include "debug_pins.h"

/* D70 Debug Pin (Port defined dynamically by CubeMX macro) */
void debug_d70_set(void) {
    D70_COMP_DEBUG_GPIO_Port->BSRR = D70_COMP_DEBUG_Pin;
}

void debug_d70_clr(void) {
    D70_COMP_DEBUG_GPIO_Port->BSRR = (uint32_t)D70_COMP_DEBUG_Pin << 16;
}

/* PF4 Debug Pin (GPIOF) */
void debug_pf4_set(void) {
    GPIOF->BSRR = PF4_COMP_DEBUG_Pin;
}

void debug_pf4_clr(void) {
    GPIOF->BSRR = (uint32_t)PF4_COMP_DEBUG_Pin << 16;
}

/* PG12 Debug Pin (GPIOG) */
void debug_pg12_set(void) {
    GPIOG->BSRR = PG12_COMP_DEBUG_Pin;
}

void debug_pg12_clr(void) {
    GPIOG->BSRR = (uint32_t)PG12_COMP_DEBUG_Pin << 16;
}