#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "crypto_ops.h"

void test_crypto_init() {
    printf("Testing crypto_init...\n");
    mcu_rot_status_t status = crypto_init();
    assert(status == MCU_ROT_SUCCESS);
    printf("✓ crypto_init passed\n");
}

void test_random_generation() {
    printf("Testing random number generation...\n");
    
    uint8_t buf1[32], buf2[32];
    
    mcu_rot_status_t status = get_random_bytes(buf1, sizeof(buf1));
    assert(status == MCU_ROT_SUCCESS);
    
    status = get_random_bytes(buf2, sizeof(buf2));
    assert(status == MCU_ROT_SUCCESS);
    
    // In real implementation, these should be different
    // For stub, we just verify it fills the buffer
    int all_zero = 1;
    for (size_t i = 0; i < sizeof(buf1); i++) {
        if (buf1[i] != 0) {
            all_zero = 0;
            break;
        }
    }
    assert(!all_zero);
    
    printf("✓ Random generation passed\n");
}

void test_secure_operations() {
    printf("Testing secure memory operations...\n");
    
    uint8_t buffer[64];
    memset(buffer, 0xAA, sizeof(buffer));
    
    // Test secure_zero
    secure_zero(buffer, sizeof(buffer));
    for (size_t i = 0; i < sizeof(buffer); i++) {
        assert(buffer[i] == 0);
    }
    
    // Test secure_compare
    uint8_t a[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    uint8_t b[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    uint8_t c[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0};
    
    assert(secure_compare(a, b, 16) == 0);
    assert(secure_compare(a, c, 16) != 0);
    
    printf("✓ Secure operations passed\n");
}

void test_hash_operations() {
    printf("Testing hash operations...\n");
    
    uint8_t data[] = "Hello, MCU-RoT!";
    uint8_t hash[MCU_ROT_HASH_SIZE];
    
    mcu_rot_status_t status = sha256(data, sizeof(data), hash);
    assert(status == MCU_ROT_SUCCESS);
    
    #ifdef USE_RUST_CRYPTO
    // With Rust crypto, verify hash is not all zeros (real SHA256)
    int all_zero = 1;
    for (size_t i = 0; i < MCU_ROT_HASH_SIZE; i++) {
        if (hash[i] != 0) {
            all_zero = 0;
            break;
        }
    }
    assert(!all_zero);
    
    // Test consistency - same input should produce same hash
    uint8_t hash2[MCU_ROT_HASH_SIZE];
    status = sha256(data, sizeof(data), hash2);
    assert(status == MCU_ROT_SUCCESS);
    assert(memcmp(hash, hash2, MCU_ROT_HASH_SIZE) == 0);
    printf("✓ Real SHA256 hash operations passed\n");
    #else
    // Verify hash is filled with stub pattern
    assert(hash[0] == 0xAA);
    printf("✓ Stub hash operations passed\n");
    #endif
}

int main() {
    printf("=== MCU-RoT Crypto Tests ===\n");
    
    test_crypto_init();
    test_random_generation();
    test_secure_operations();
    test_hash_operations();
    
    printf("\nAll crypto tests passed!\n");
    return 0;
}