#ifndef MCU_ROT_PROTOCOL_H
#define MCU_ROT_PROTOCOL_H

#include "mcu_rot_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Protocol version */
#define PROTOCOL_VERSION_MAJOR 1
#define PROTOCOL_VERSION_MINOR 0
#define PROTOCOL_MAGIC "MROT"

/* Message types */
typedef enum {
    MSG_TYPE_HELLO              = 0x0001,
    MSG_TYPE_CHALLENGE          = 0x0002,
    MSG_TYPE_RESPONSE           = 0x0003,
    MSG_TYPE_SESSION_ESTABLISHED = 0x0004,
    MSG_TYPE_KEY_REQUEST        = 0x0010,
    MSG_TYPE_KEY_RESPONSE       = 0x0011,
    MSG_TYPE_ERROR              = 0x00FF,
    MSG_TYPE_CLOSE_SESSION      = 0x0020,
    MSG_TYPE_SESSION_CLOSED     = 0x0021
} message_type_t;

/* Protocol header */
typedef struct __attribute__((packed)) {
    uint8_t  magic[4];
    uint16_t version;
    uint16_t message_type;
    uint32_t length;
    uint32_t sequence_num;
} protocol_header_t;

/* Hello message */
typedef struct __attribute__((packed)) {
    protocol_header_t header;
    uint16_t client_version;
    uint8_t  supported_features[8];
} msg_hello_t;

/* Challenge message */
typedef struct __attribute__((packed)) {
    protocol_header_t header;
    uint8_t  nonce[32];
    uint8_t  mcu_attestation[64];
    uint8_t  signature[64];
} msg_challenge_t;

/* Key request message */
typedef struct __attribute__((packed)) {
    protocol_header_t header;
    uint32_t quote_type;
    uint32_t quote_length;
    uint32_t collateral_length;  /* Length of collateral data (0 if none) */
    uint8_t  key_id[16];
    uint8_t  nonce[32];
    /* Variable length data follows:
     * - quote_length bytes of quote data
     * - collateral_length bytes of collateral data (if collateral_length > 0)
     */
} msg_key_request_t;

/* Key response message */
typedef struct __attribute__((packed)) {
    protocol_header_t header;
    uint8_t  encrypted_key[48];
    uint8_t  key_metadata[32];
    uint8_t  hmac[32];
} msg_key_response_t;

/* Error codes */
enum protocol_error_code {
    ERR_INVALID_QUOTE      = 0x1001,
    ERR_QUOTE_EXPIRED      = 0x1002,
    ERR_INVALID_SIGNATURE  = 0x1003,
    ERR_RATE_LIMIT         = 0x1004,
    ERR_INTERNAL           = 0x1005,
    ERR_UNSUPPORTED        = 0x1006,
    ERR_INVALID_SESSION    = 0x1007,
    ERR_TAMPER_DETECTED    = 0x1008
};

/* Error message */
typedef struct __attribute__((packed)) {
    protocol_header_t header;
    uint32_t error_code;
    uint8_t  error_details[64];
} msg_error_t;

/* Protocol handler functions */
mcu_rot_status_t protocol_init(void);
mcu_rot_status_t protocol_process_message(const uint8_t *in_buf, size_t in_len,
                                         uint8_t *out_buf, size_t *out_len);
mcu_rot_status_t protocol_close_session(uint32_t session_id);
mcu_rot_status_t protocol_get_session_info(uint32_t session_id, session_info_t *info);

/* Message parsing functions */
mcu_rot_status_t parse_header(const uint8_t *buf, size_t len, protocol_header_t *header);
mcu_rot_status_t validate_message(const uint8_t *buf, size_t len);
mcu_rot_status_t serialize_message(const void *msg, size_t msg_size, 
                                  uint8_t *buf, size_t *buf_len);

#ifdef __cplusplus
}
#endif

#endif /* MCU_ROT_PROTOCOL_H */