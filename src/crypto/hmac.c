#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

mcu_rot_status_t hmac_sha256(const uint8_t *key, size_t key_len,
                             const uint8_t *data, size_t data_len,
                             uint8_t *mac) {
    if (!key || key_len == 0 || !data || data_len == 0 || !mac) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[HMAC] Computing HMAC-SHA256 over %zu bytes\n", data_len);
    
    /* Stub: Simple pattern based on key and data */
    memset(mac, 0xBB, MCU_ROT_HMAC_SIZE);
    for (size_t i = 0; i < MCU_ROT_HMAC_SIZE; i++) {
        mac[i] ^= key[i % key_len];
        if (i < data_len) {
            mac[i] ^= data[i];
        }
    }
    #else
    /* TODO: Use hardware HMAC engine */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t hmac_verify(const uint8_t *key, size_t key_len,
                             const uint8_t *data, size_t data_len,
                             const uint8_t *mac) {
    uint8_t computed_mac[MCU_ROT_HMAC_SIZE];
    mcu_rot_status_t status;
    
    status = hmac_sha256(key, key_len, data, data_len, computed_mac);
    if (status != MCU_ROT_SUCCESS) {
        return status;
    }
    
    if (secure_compare(computed_mac, mac, MCU_ROT_HMAC_SIZE) != 0) {
        return MCU_ROT_ERROR_AUTH_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}