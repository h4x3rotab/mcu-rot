#include <stdio.h>
#include <string.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE

/* Emulated PUF uses a fixed seed for deterministic behavior */
static const uint8_t EMULATED_PUF_SEED[] = {
    0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
    0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00
};

mcu_rot_status_t puf_init(void) {
    printf("[PUF] Physical Unclonable Function initialized (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t puf_enroll(uint8_t *activation_code, size_t *ac_size) {
    if (!activation_code || !ac_size || *ac_size < 256) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    printf("[PUF] Enrolling PUF (emulated)\n");
    
    /* Emulated activation code */
    memset(activation_code, 0xAC, 256);
    *ac_size = 256;
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t puf_start(const uint8_t *activation_code, size_t ac_size) {
    if (!activation_code || ac_size != 256) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    printf("[PUF] Starting PUF with activation code (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t puf_generate_key(uint8_t *key, size_t key_size) {
    if (!key || key_size != 32) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    printf("[PUF] Generating %zu-byte key from PUF (emulated)\n", key_size);
    
    /* Use fixed seed for emulation */
    memcpy(key, EMULATED_PUF_SEED, key_size);
    
    return MCU_ROT_SUCCESS;
}

#else

/* Hardware PUF driver implementation for LPC55S6x would go here */

#endif /* EMULATION_MODE */