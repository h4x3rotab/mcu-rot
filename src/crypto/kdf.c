#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

/* NIST SP 800-108 KDF in Counter Mode */
mcu_rot_status_t kdf_derive_domain_key(const uint8_t *root_key,
                                       const char *label,
                                       const uint8_t *context, size_t context_len,
                                       uint8_t *out_key, size_t out_len) {
    if (!root_key || !label || !out_key || out_len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[KDF] Deriving domain key for label: %s\n", label);
    /* Stub: XOR root key with label hash */
    for (size_t i = 0; i < out_len; i++) {
        out_key[i] = root_key[i % MCU_ROT_KEY_SIZE] ^ label[i % strlen(label)];
        if (context && context_len > 0) {
            out_key[i] ^= context[i % context_len];
        }
    }
    #else
    /* TODO: Implement real KDF using hardware crypto */
    #endif
    
    return MCU_ROT_SUCCESS;
}

/* Get device root key derived from PUF */
mcu_rot_status_t get_device_root_key(uint8_t *key) {
    if (!key) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    fprintf(stderr, "[KDF] Getting device root key (emulation)\n");
    /* Stub: Generate deterministic key for emulation */
    const uint8_t seed[] = "mcu_rot_device_root_key_seed_12345678";
    memcpy(key, seed, 32);
    #else
    /* TODO: Use PUF to derive device-unique root key */
    extern mcu_rot_status_t puf_derive_key(uint8_t *key);
    return puf_derive_key(key);
    #endif
    
    return MCU_ROT_SUCCESS;
}