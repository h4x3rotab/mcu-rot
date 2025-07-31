#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

mcu_rot_status_t aes_gcm_encrypt(const uint8_t *key,
                                 const uint8_t *plaintext, size_t pt_len,
                                 const uint8_t *aad, size_t aad_len,
                                 const uint8_t *iv,
                                 uint8_t *ciphertext,
                                 uint8_t *tag) {
    if (!key || !iv || !tag) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (pt_len > 0 && (!plaintext || !ciphertext)) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[AES-GCM] Encrypting %zu bytes\n", pt_len);
    
    /* Stub: Simple XOR encryption */
    for (size_t i = 0; i < pt_len; i++) {
        ciphertext[i] = plaintext[i] ^ key[i % MCU_ROT_KEY_SIZE] ^ iv[i % MCU_ROT_GCM_IV_SIZE];
    }
    
    /* Stub tag */
    memset(tag, 0xCC, MCU_ROT_GCM_TAG_SIZE);
    if (aad && aad_len > 0) {
        tag[0] ^= aad[0];
    }
    #else
    /* TODO: Use hardware AES-GCM engine */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t aes_gcm_decrypt(const uint8_t *key,
                                 const uint8_t *ciphertext, size_t ct_len,
                                 const uint8_t *aad, size_t aad_len,
                                 const uint8_t *iv,
                                 const uint8_t *tag,
                                 uint8_t *plaintext) {
    if (!key || !iv || !tag) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (ct_len > 0 && (!ciphertext || !plaintext)) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[AES-GCM] Decrypting %zu bytes\n", ct_len);
    
    /* Stub: Verify tag */
    if (tag[0] != 0xCC) {
        if (aad && aad_len > 0 && tag[0] != (0xCC ^ aad[0])) {
            return MCU_ROT_ERROR_AUTH_FAIL;
        }
    }
    
    /* Stub: Simple XOR decryption */
    for (size_t i = 0; i < ct_len; i++) {
        plaintext[i] = ciphertext[i] ^ key[i % MCU_ROT_KEY_SIZE] ^ iv[i % MCU_ROT_GCM_IV_SIZE];
    }
    #else
    /* TODO: Use hardware AES-GCM engine */
    #endif
    
    return MCU_ROT_SUCCESS;
}