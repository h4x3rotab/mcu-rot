#include <stdio.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE
#include <stdlib.h>
#include <time.h>

static int g_trng_initialized = 0;

mcu_rot_status_t trng_init(void) {
    printf("[TRNG] True Random Number Generator initialized (emulated)\n");
    
    if (!g_trng_initialized) {
        srand(time(NULL));
        g_trng_initialized = 1;
    }
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t trng_get_random(uint8_t *data, size_t len) {
    if (!data || len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (!g_trng_initialized) {
        return MCU_ROT_ERROR_INVALID_STATE;
    }
    
    /* Use stdlib random for emulation */
    for (size_t i = 0; i < len; i++) {
        data[i] = (uint8_t)(rand() & 0xFF);
    }
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t trng_health_check(void) {
    printf("[TRNG] Health check passed (emulated)\n");
    return MCU_ROT_SUCCESS;
}

#else

/* Hardware TRNG driver implementation for LPC55S6x would go here */

#endif /* EMULATION_MODE */