#ifndef MCU_ROT_TYPES_H
#define MCU_ROT_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Status codes */
typedef enum {
    MCU_ROT_SUCCESS = 0,
    MCU_ROT_ERROR_INVALID_PARAM,
    MCU_ROT_ERROR_INVALID_STATE,
    MCU_ROT_ERROR_BUFFER_TOO_SMALL,
    MCU_ROT_ERROR_CRYPTO_FAIL,
    MCU_ROT_ERROR_QUOTE_INVALID,
    MCU_ROT_ERROR_QUOTE_EXPIRED,
    MCU_ROT_ERROR_AUTH_FAIL,
    MCU_ROT_ERROR_RATE_LIMIT,
    MCU_ROT_ERROR_TAMPER_DETECTED,
    MCU_ROT_ERROR_INTERNAL,
    MCU_ROT_ERROR_NOT_SUPPORTED,
    MCU_ROT_ERROR_TIMEOUT,
    MCU_ROT_ERROR_INVALID_SESSION
} mcu_rot_status_t;

/* Crypto constants */
#define MCU_ROT_KEY_SIZE        32  /* 256 bits */
#define MCU_ROT_NONCE_SIZE      32  /* 256 bits */
#define MCU_ROT_HASH_SIZE       32  /* SHA-256 */
#define MCU_ROT_HMAC_SIZE       32  /* HMAC-SHA256 */
#define MCU_ROT_AES_BLOCK_SIZE  16  /* 128 bits */
#define MCU_ROT_GCM_TAG_SIZE    16  /* 128 bits */
#define MCU_ROT_GCM_IV_SIZE     12  /* 96 bits */

/* TEE types */
typedef enum {
    TEE_TYPE_SGX = 1,
    TEE_TYPE_TDX = 2
} tee_type_t;

/* TEE identity structure */
typedef struct {
    uint8_t mrenclave[32];
    uint8_t mrsigner[32];
    uint16_t isv_prod_id;
    uint16_t isv_svn;
} tee_identity_t;

/* Key identifier */
typedef struct {
    uint8_t id[16];
    uint32_t usage_flags;
    uint32_t algorithm;
} key_id_t;

/* Session information */
typedef struct {
    uint32_t session_id;
    uint8_t session_key[MCU_ROT_KEY_SIZE];
    uint8_t mac_key[MCU_ROT_KEY_SIZE];
    uint64_t created_time;
    uint64_t last_activity;
    uint32_t message_count;
    tee_identity_t peer_identity;
} session_info_t;

/* Quote validation result */
typedef struct {
    bool valid;
    tee_type_t tee_type;
    tee_identity_t identity;
    uint64_t timestamp;
    uint32_t tcb_status;
} quote_validation_result_t;

/* Secure buffer for sensitive data */
typedef struct {
    uint8_t *data;
    size_t size;
    bool locked;
} secure_buffer_t;

/* Callback function types */
typedef void (*mcu_rot_log_fn)(const char *msg, int level);
typedef void (*mcu_rot_tamper_fn)(uint32_t tamper_flags);

#ifdef __cplusplus
}
#endif

#endif /* MCU_ROT_TYPES_H */