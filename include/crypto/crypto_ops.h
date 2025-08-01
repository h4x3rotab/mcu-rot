#ifndef MCU_ROT_CRYPTO_OPS_H
#define MCU_ROT_CRYPTO_OPS_H

#include "mcu_rot_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Key derivation functions */
mcu_rot_status_t kdf_derive_domain_key(const uint8_t *root_key,
                                       const char *label,
                                       const uint8_t *context, size_t context_len,
                                       uint8_t *out_key, size_t out_len);

mcu_rot_status_t get_device_root_key(uint8_t *key);

mcu_rot_status_t hkdf_derive_tee_key(const uint8_t *master_key,
                                     const tee_identity_t *identity,
                                     const key_id_t *key_id,
                                     const uint8_t *nonce,
                                     uint8_t *out_key);

/* AES-GCM operations */
mcu_rot_status_t aes_gcm_encrypt(const uint8_t *key,
                                 const uint8_t *plaintext, size_t pt_len,
                                 const uint8_t *aad, size_t aad_len,
                                 const uint8_t *iv,
                                 uint8_t *ciphertext,
                                 uint8_t *tag);

mcu_rot_status_t aes_gcm_decrypt(const uint8_t *key,
                                 const uint8_t *ciphertext, size_t ct_len,
                                 const uint8_t *aad, size_t aad_len,
                                 const uint8_t *iv,
                                 const uint8_t *tag,
                                 uint8_t *plaintext);

/* HMAC operations */
mcu_rot_status_t hmac_sha256(const uint8_t *key, size_t key_len,
                             const uint8_t *data, size_t data_len,
                             uint8_t *mac);

mcu_rot_status_t hmac_verify(const uint8_t *key, size_t key_len,
                             const uint8_t *data, size_t data_len,
                             const uint8_t *mac);

/* Hash operations */
mcu_rot_status_t sha256(const uint8_t *data, size_t len, uint8_t *hash);

/* ECDSA operations */
mcu_rot_status_t ecdsa_sign(const uint8_t *private_key,
                            const uint8_t *message, size_t msg_len,
                            uint8_t *signature);

mcu_rot_status_t ecdsa_verify(const uint8_t *public_key,
                              const uint8_t *message, size_t msg_len,
                              const uint8_t *signature);

/* Random number generation */
mcu_rot_status_t get_random_bytes(uint8_t *buf, size_t len);
mcu_rot_status_t generate_nonce(uint8_t *nonce);

/* Secure memory operations */
void secure_zero(void *ptr, size_t len);
int secure_compare(const void *a, const void *b, size_t len);

/* DCAP quote validation */
mcu_rot_status_t validate_dcap_quote(const uint8_t *quote, size_t quote_len,
                                    const uint8_t *collateral, size_t collateral_len,
                                    quote_validation_result_t *result);

/* Crypto subsystem initialization */
mcu_rot_status_t crypto_init(void);
mcu_rot_status_t crypto_self_test(void);

#ifdef __cplusplus
}
#endif

#endif /* MCU_ROT_CRYPTO_OPS_H */