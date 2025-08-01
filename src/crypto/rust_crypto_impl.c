#ifdef USE_RUST_CRYPTO

#include "crypto_ops.h"
#include "rust_crypto.h"
#include <string.h>
#include <stdio.h>

/* Initialize crypto with Rust backend */
mcu_rot_status_t crypto_init(void) {
    fprintf(stderr, "[CRYPTO] Initializing crypto subsystem (Rust backend)\n");
    
    int result = rust_crypto_init();
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] Rust crypto initialization failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* Self-test using Rust crypto */
mcu_rot_status_t crypto_self_test(void) {
    fprintf(stderr, "[CRYPTO] Running self-test (Rust backend)\n");
    
    /* Test HMAC functionality */
    const uint8_t test_key[] = "test_key_for_self_test";
    const uint8_t test_data[] = "test_data_for_hmac";
    uint8_t mac1[32], mac2[32];
    
    int result = rust_hmac_sha256(test_key, sizeof(test_key) - 1,
                                 test_data, sizeof(test_data) - 1,
                                 mac1, sizeof(mac1));
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] HMAC self-test failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    /* Test consistency */
    result = rust_hmac_sha256(test_key, sizeof(test_key) - 1,
                             test_data, sizeof(test_data) - 1,
                             mac2, sizeof(mac2));
    if (result != RUST_MCU_ROT_SUCCESS || memcmp(mac1, mac2, 32) != 0) {
        fprintf(stderr, "[CRYPTO] HMAC consistency test failed\n");
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    fprintf(stderr, "[CRYPTO] Self-test passed (Rust backend)\n");
    return MCU_ROT_SUCCESS;
}

/* HKDF using Rust implementation */
mcu_rot_status_t hkdf_derive_tee_key(const uint8_t *master_key,
                                     const tee_identity_t *identity,
                                     const key_id_t *key_id,
                                     const uint8_t *nonce,
                                     uint8_t *out_key) {
    if (!master_key || !identity || !key_id || !nonce || !out_key) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* Convert C structures to Rust-compatible format */
    rust_tee_identity_t rust_identity;
    memcpy(rust_identity.mrenclave, identity->mrenclave, 32);
    memcpy(rust_identity.mrsigner, identity->mrsigner, 32);
    rust_identity.isv_prod_id = identity->isv_prod_id;
    rust_identity.isv_svn = identity->isv_svn;
    
    int result = rust_derive_tee_key(
        master_key, MCU_ROT_KEY_SIZE,
        &rust_identity,
        key_id->id, sizeof(key_id->id),
        nonce, MCU_ROT_NONCE_SIZE,
        out_key, MCU_ROT_KEY_SIZE
    );
    
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] HKDF key derivation failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* HMAC using Rust implementation */
mcu_rot_status_t hmac_sha256(const uint8_t *key, size_t key_len,
                             const uint8_t *data, size_t data_len,
                             uint8_t *mac) {
    if (!key || key_len == 0 || !data || data_len == 0 || !mac) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    int result = rust_hmac_sha256(key, key_len, data, data_len, mac, MCU_ROT_HMAC_SIZE);
    
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] HMAC computation failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* AES-GCM using Rust implementation */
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
    
    int result = rust_aes_gcm_encrypt(
        key, iv,
        aad, aad_len,
        plaintext, pt_len,
        ciphertext, tag
    );
    
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] AES-GCM encryption failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* DCAP quote validation using Rust implementation */
mcu_rot_status_t validate_dcap_quote(const uint8_t *quote, size_t quote_len,
                                     const uint8_t *collateral, size_t collateral_len,
                                     quote_validation_result_t *result) {
    if (!quote || quote_len == 0 || !result) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    rust_quote_validation_result_t rust_result;
    
    int status = rust_validate_dcap_quote(
        quote, quote_len,
        collateral, collateral_len,
        &rust_result
    );
    
    if (status != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] DCAP quote validation failed: %d\n", status);
        switch (status) {
            case RUST_MCU_ROT_ERROR_QUOTE_INVALID:
                return MCU_ROT_ERROR_QUOTE_INVALID;
            case RUST_MCU_ROT_ERROR_QUOTE_EXPIRED:
                return MCU_ROT_ERROR_QUOTE_EXPIRED;
            default:
                return MCU_ROT_ERROR_CRYPTO_FAIL;
        }
    }
    
    /* Convert Rust result to C structure */
    result->valid = rust_result.valid != 0;
    result->tee_type = (tee_type_t)rust_result.tee_type;
    memcpy(result->identity.mrenclave, rust_result.identity.mrenclave, 32);
    memcpy(result->identity.mrsigner, rust_result.identity.mrsigner, 32);
    result->identity.isv_prod_id = rust_result.identity.isv_prod_id;
    result->identity.isv_svn = rust_result.identity.isv_svn;
    result->timestamp = rust_result.timestamp;
    result->tcb_status = rust_result.tcb_status;
    
    fprintf(stderr, "[CRYPTO] DCAP quote validation successful: valid=%s, type=%u\n",
           result->valid ? "true" : "false", result->tee_type);
    
    return MCU_ROT_SUCCESS;
}

/* SHA256 hash using Rust implementation */
mcu_rot_status_t sha256(const uint8_t *data, size_t len, uint8_t *hash) {
    if (!data || len == 0 || !hash) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    int result = rust_sha256(data, len, hash, MCU_ROT_HASH_SIZE);
    
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] SHA256 computation failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* Get device root key using Rust crypto */
mcu_rot_status_t get_device_root_key(uint8_t *key) {
    if (!key) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    int result = rust_get_device_root_key(key, MCU_ROT_KEY_SIZE);
    
    if (result != RUST_MCU_ROT_SUCCESS) {
        fprintf(stderr, "[CRYPTO] Device root key derivation failed: %d\n", result);
        return MCU_ROT_ERROR_CRYPTO_FAIL;
    }
    
    return MCU_ROT_SUCCESS;
}

/* Quote validation wrapper */
mcu_rot_status_t validate_quote(tee_type_t quote_type, const uint8_t *quote, size_t quote_len,
                               quote_validation_result_t *result) {
    (void)quote_type; /* Suppress unused parameter warning */
    
    if (!quote || quote_len == 0 || !result) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* For now, use DCAP validation for all quote types */
    return validate_dcap_quote(quote, quote_len, NULL, 0, result);
}

/* Secure utility functions using Rust crypto */
void secure_zero(void *ptr, size_t len) {
    #ifdef USE_RUST_CRYPTO
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (len--) {
        *p++ = 0;
    }
    #else
    memset(ptr, 0, len);
    #endif
}

int secure_compare(const void *a, const void *b, size_t len) {
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    uint8_t result = 0;
    
    for (size_t i = 0; i < len; i++) {
        result |= pa[i] ^ pb[i];
    }
    
    return result == 0 ? 0 : -1;  // Return 0 for equal, -1 for different
}

#endif /* USE_RUST_CRYPTO */