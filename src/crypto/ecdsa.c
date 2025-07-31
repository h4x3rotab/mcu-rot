#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

mcu_rot_status_t ecdsa_sign(const uint8_t *private_key,
                            const uint8_t *message, size_t msg_len,
                            uint8_t *signature) {
    if (!private_key || !message || msg_len == 0 || !signature) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[ECDSA] Signing %zu bytes\n", msg_len);
    
    /* Stub: Create fake signature */
    memset(signature, 0xDD, 64); /* P-256 signature is 64 bytes */
    
    /* Mix in some data to make it look different */
    for (size_t i = 0; i < 32 && i < msg_len; i++) {
        signature[i] ^= message[i];
        signature[32 + i] ^= private_key[i % 32];
    }
    #else
    /* TODO: Use CASPER ECC engine */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t ecdsa_verify(const uint8_t *public_key,
                              const uint8_t *message, size_t msg_len,
                              const uint8_t *signature) {
    if (!public_key || !message || msg_len == 0 || !signature) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[ECDSA] Verifying signature over %zu bytes\n", msg_len);
    
    /* Stub: Accept signatures starting with 0xDD */
    if (signature[0] == 0xDD || (signature[0] == (0xDD ^ message[0]))) {
        return MCU_ROT_SUCCESS;
    }
    
    return MCU_ROT_ERROR_AUTH_FAIL;
    #else
    /* TODO: Use CASPER ECC engine */
    #endif
}