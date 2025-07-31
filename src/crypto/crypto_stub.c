#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

/* Stub implementations for testing */

mcu_rot_status_t crypto_init(void) {
    fprintf(stderr, "[CRYPTO] Initializing crypto subsystem (stub)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t crypto_self_test(void) {
    fprintf(stderr, "[CRYPTO] Running self-test (stub)\n");
    return MCU_ROT_SUCCESS;
}

/* Random functions are in random.c */

void secure_zero(void *ptr, size_t len) {
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (len--) {
        *p++ = 0;
    }
}

int secure_compare(const void *a, const void *b, size_t len) {
    const volatile uint8_t *pa = a;
    const volatile uint8_t *pb = b;
    uint8_t diff = 0;
    
    for (size_t i = 0; i < len; i++) {
        diff |= pa[i] ^ pb[i];
    }
    
    return diff == 0 ? 0 : 1;
}

mcu_rot_status_t sha256(const uint8_t *data, size_t len, uint8_t *hash) {
    (void)data;
    (void)len;
    /* Stub: just fill with pattern */
    memset(hash, 0xAA, MCU_ROT_HASH_SIZE);
    return MCU_ROT_SUCCESS;
}

/* HMAC functions are in hmac.c */