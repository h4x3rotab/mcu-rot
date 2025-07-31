#include <stdio.h>
#include <string.h>
#include <assert.h>

#ifdef USE_RUST_CRYPTO
#include "rust_crypto.h"

void test_rust_crypto_init() {
    printf("Testing Rust crypto initialization...\n");
    int result = rust_crypto_init();
    assert(result == RUST_MCU_ROT_SUCCESS);
    printf("✓ Rust crypto init passed\n");
}

void test_rust_hmac() {
    printf("Testing Rust HMAC-SHA256...\n");
    
    const uint8_t key[] = "test_hmac_key";
    const uint8_t data[] = "test_data_for_hmac_computation";
    uint8_t mac1[32], mac2[32];
    
    // Compute HMAC twice
    int result1 = rust_hmac_sha256(key, sizeof(key) - 1, data, sizeof(data) - 1, mac1, 32);
    int result2 = rust_hmac_sha256(key, sizeof(key) - 1, data, sizeof(data) - 1, mac2, 32);
    
    assert(result1 == RUST_MCU_ROT_SUCCESS);
    assert(result2 == RUST_MCU_ROT_SUCCESS);
    
    // Results should be identical
    assert(memcmp(mac1, mac2, 32) == 0);
    
    // MAC should not be all zeros
    uint8_t zero_mac[32] = {0};
    assert(memcmp(mac1, zero_mac, 32) != 0);
    
    printf("✓ Rust HMAC test passed\n");
}

void test_rust_aes_gcm() {
    printf("Testing Rust AES-256-GCM...\n");
    
    const uint8_t key[32] = {0x42}; // Simple test key
    const uint8_t iv[12] = {0x43};  // Simple IV
    const uint8_t aad[] = "additional_auth_data";
    const uint8_t plaintext[] = "Hello, Rust crypto world!";
    
    uint8_t ciphertext[sizeof(plaintext)];
    uint8_t tag[16];
    uint8_t decrypted[sizeof(plaintext)];
    
    // Encrypt
    int result = rust_aes_gcm_encrypt(
        key, iv,
        aad, sizeof(aad) - 1,
        plaintext, sizeof(plaintext) - 1,
        ciphertext, tag
    );
    
    assert(result == RUST_MCU_ROT_SUCCESS);
    
    // Ciphertext should be different from plaintext
    assert(memcmp(plaintext, ciphertext, sizeof(plaintext) - 1) != 0);
    
    printf("✓ Rust AES-GCM encryption test passed\n");
}

void test_rust_hkdf() {
    printf("Testing Rust HKDF key derivation...\n");
    
    const uint8_t master_key[32] = {0x44}; // Simple master key
    const uint8_t nonce[32] = {0x45};      // Simple nonce
    const uint8_t key_id[] = "test_key_identifier";
    
    rust_tee_identity_t identity = {
        .mrenclave = {0x01},
        .mrsigner = {0x02},
        .isv_prod_id = 1,
        .isv_svn = 2
    };
    
    uint8_t derived_key1[32];
    uint8_t derived_key2[32];
    
    // Derive key twice with same parameters
    int result1 = rust_derive_tee_key(
        master_key, 32,
        &identity,
        key_id, sizeof(key_id) - 1,
        nonce, 32,
        derived_key1, 32
    );
    
    int result2 = rust_derive_tee_key(
        master_key, 32,
        &identity, 
        key_id, sizeof(key_id) - 1,
        nonce, 32,
        derived_key2, 32
    );
    
    assert(result1 == RUST_MCU_ROT_SUCCESS);
    assert(result2 == RUST_MCU_ROT_SUCCESS);
    
    // Results should be identical (deterministic)
    assert(memcmp(derived_key1, derived_key2, 32) == 0);
    
    // Derived key should be different from master key
    assert(memcmp(derived_key1, master_key, 32) != 0);
    
    printf("✓ Rust HKDF test passed\n");
}

int main() {
    printf("=== Rust Crypto Integration Tests ===\n");
    
    test_rust_crypto_init();
    test_rust_hmac();
    test_rust_aes_gcm();
    test_rust_hkdf();
    
    printf("\nAll Rust crypto integration tests passed!\n");
    return 0;
}

#else

int main() {
    printf("Rust crypto not enabled - skipping integration tests\n");
    return 0;
}

#endif /* USE_RUST_CRYPTO */