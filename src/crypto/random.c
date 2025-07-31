#include "crypto_ops.h"
#include <stdio.h>

#ifdef EMULATION_MODE
#include <stdlib.h>
#include <time.h>

static int g_random_initialized = 0;

static void ensure_random_init(void) {
    if (!g_random_initialized) {
        srand(time(NULL));
        g_random_initialized = 1;
    }
}
#endif

mcu_rot_status_t get_random_bytes(uint8_t *buf, size_t len) {
    if (!buf || len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    ensure_random_init();
    printf("[RNG] Generating %zu random bytes\n", len);
    
    /* Use stdlib random for emulation */
    for (size_t i = 0; i < len; i++) {
        buf[i] = (uint8_t)(rand() & 0xFF);
    }
    #else
    /* TODO: Use hardware TRNG */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t generate_nonce(uint8_t *nonce) {
    return get_random_bytes(nonce, MCU_ROT_NONCE_SIZE);
}