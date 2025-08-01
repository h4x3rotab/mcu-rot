#ifndef RUST_CRYPTO_H
#define RUST_CRYPTO_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* C-compatible structures matching Rust */
typedef struct {
    uint8_t mrenclave[32];
    uint8_t mrsigner[32];
    uint16_t isv_prod_id;
    uint16_t isv_svn;
} rust_tee_identity_t;

typedef struct {
    int valid;              /* 1 for true, 0 for false */
    uint32_t tee_type;
    rust_tee_identity_t identity;
    uint64_t timestamp;
    uint32_t tcb_status;
} rust_quote_validation_result_t;

/* TEE types */
#define RUST_TEE_TYPE_SGX 1
#define RUST_TEE_TYPE_TDX 2

/* TCB status values */
#define RUST_TCB_STATUS_OK 0
#define RUST_TCB_STATUS_OUT_OF_DATE 1
#define RUST_TCB_STATUS_REVOKED 2
#define RUST_TCB_STATUS_CONFIGURATION_NEEDED 3

/* Error codes (matching MCU-RoT) */
#define RUST_MCU_ROT_SUCCESS 0
#define RUST_MCU_ROT_ERROR_INVALID_PARAM 1
#define RUST_MCU_ROT_ERROR_CRYPTO_FAIL 2
#define RUST_MCU_ROT_ERROR_QUOTE_INVALID 3
#define RUST_MCU_ROT_ERROR_QUOTE_EXPIRED 4
#define RUST_MCU_ROT_ERROR_INTERNAL 10

/* Function declarations */

/**
 * Initialize the Rust crypto library
 * @return 0 on success, error code on failure
 */
int rust_crypto_init(void);

/**
 * Validate DCAP quote and extract TEE identity
 * @param quote Pointer to quote bytes
 * @param quote_len Length of quote in bytes
 * @param collateral Pointer to collateral bytes (can be NULL)
 * @param collateral_len Length of collateral in bytes
 * @param result Pointer to result structure to fill
 * @return 0 on success, error code on failure
 */
int rust_validate_dcap_quote(
    const uint8_t* quote,
    size_t quote_len,
    const uint8_t* collateral,
    size_t collateral_len,
    rust_quote_validation_result_t* result
);

/**
 * Derive TEE-specific key using HKDF
 * @param master_key Master key for derivation
 * @param master_key_len Length of master key
 * @param identity TEE identity structure
 * @param key_id Application-specific key identifier
 * @param key_id_len Length of key identifier
 * @param nonce Random nonce for key derivation
 * @param nonce_len Length of nonce
 * @param output_key Buffer for derived key (must be 32 bytes)
 * @param output_len Length of output buffer (must be 32)
 * @return 0 on success, error code on failure
 */
int rust_derive_tee_key(
    const uint8_t* master_key,
    size_t master_key_len,
    const rust_tee_identity_t* identity,
    const uint8_t* key_id,
    size_t key_id_len,
    const uint8_t* nonce,
    size_t nonce_len,
    uint8_t* output_key,
    size_t output_len
);

/**
 * Compute HMAC-SHA256
 * @param key HMAC key
 * @param key_len Length of key
 * @param data Data to authenticate
 * @param data_len Length of data
 * @param output Buffer for HMAC output (must be at least 32 bytes)
 * @param output_len Length of output buffer
 * @return 0 on success, error code on failure
 */
int rust_hmac_sha256(
    const uint8_t* key,
    size_t key_len,
    const uint8_t* data,
    size_t data_len,
    uint8_t* output,
    size_t output_len
);

/**
 * AES-256-GCM encryption
 * @param key AES key (32 bytes)
 * @param iv Initialization vector (12 bytes)
 * @param aad Additional authenticated data (can be NULL)
 * @param aad_len Length of AAD
 * @param plaintext Data to encrypt
 * @param plaintext_len Length of plaintext
 * @param ciphertext Buffer for encrypted data
 * @param tag Buffer for authentication tag (16 bytes)
 * @return 0 on success, error code on failure
 */
int rust_aes_gcm_encrypt(
    const uint8_t* key,
    const uint8_t* iv,
    const uint8_t* aad,
    size_t aad_len,
    const uint8_t* plaintext,
    size_t plaintext_len,
    uint8_t* ciphertext,
    uint8_t* tag
);

/**
 * AES-256-GCM decryption
 * @param key AES key (32 bytes)
 * @param iv Initialization vector (12 bytes)
 * @param aad Additional authenticated data (can be NULL)
 * @param aad_len Length of AAD
 * @param ciphertext Encrypted data
 * @param ciphertext_len Length of ciphertext
 * @param tag Authentication tag (16 bytes)
 * @param plaintext Buffer for decrypted data
 * @return 0 on success, error code on failure
 */
int rust_aes_gcm_decrypt(
    const uint8_t* key,
    const uint8_t* iv,
    const uint8_t* aad,
    size_t aad_len,
    const uint8_t* ciphertext,
    size_t ciphertext_len,
    const uint8_t* tag,
    uint8_t* plaintext
);

/**
 * Compute SHA256 hash
 * @param data Data to hash
 * @param data_len Length of data
 * @param output Buffer for hash output (must be at least 32 bytes)
 * @param output_len Length of output buffer
 * @return 0 on success, error code on failure
 */
int rust_sha256(
    const uint8_t* data,
    size_t data_len,
    uint8_t* output,
    size_t output_len
);

/**
 * Get device root key (PUF-derived)
 * @param output Buffer for root key (must be at least 32 bytes)
 * @param output_len Length of output buffer
 * @return 0 on success, error code on failure
 */
int rust_get_device_root_key(
    uint8_t* output,
    size_t output_len
);

#ifdef __cplusplus
}
#endif

#endif /* RUST_CRYPTO_H */