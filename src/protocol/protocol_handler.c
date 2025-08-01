#include "protocol.h"
#include "crypto_ops.h"
#include <stdio.h>
#include <string.h>

/* External functions */
extern mcu_rot_status_t session_manager_init(void);
extern mcu_rot_status_t validate_quote(uint32_t quote_type, const uint8_t *quote, 
                                      size_t quote_len, quote_validation_result_t *result);
extern mcu_rot_status_t get_device_root_key(uint8_t *key);

/* Forward declarations */
static mcu_rot_status_t handle_key_request(const uint8_t *message, size_t message_len,
                                          uint8_t *out_buf, size_t *out_len);

mcu_rot_status_t protocol_init(void) {
    fprintf(stderr, "[PROTOCOL] Initializing protocol handler\n");
    return session_manager_init();
}

mcu_rot_status_t protocol_process_message(const uint8_t *in_buf, size_t in_len,
                                         uint8_t *out_buf, size_t *out_len) {
    protocol_header_t header;
    
    if (in_len < sizeof(protocol_header_t)) {
        printf("[PROTOCOL] Message too short\n");
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    memcpy(&header, in_buf, sizeof(header));
    
    /* Check magic */
    if (memcmp(header.magic, PROTOCOL_MAGIC, 4) != 0) {
        fprintf(stderr, "[PROTOCOL] Invalid magic\n");
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    fprintf(stderr, "[PROTOCOL] Received message type: 0x%04X, length: %u\n", 
           header.message_type, header.length);
    
    /* Simple echo response for testing */
    switch (header.message_type) {
        case MSG_TYPE_HELLO:
            fprintf(stderr, "[PROTOCOL] Processing HELLO message\n");
            /* Create CHALLENGE response */
            if (*out_len >= sizeof(msg_challenge_t)) {
                msg_challenge_t *challenge = (msg_challenge_t *)out_buf;
                memcpy(challenge->header.magic, PROTOCOL_MAGIC, 4);
                challenge->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
                challenge->header.message_type = MSG_TYPE_CHALLENGE;
                challenge->header.length = sizeof(msg_challenge_t) - sizeof(protocol_header_t);
                challenge->header.sequence_num = header.sequence_num + 1;
                
                fprintf(stderr, "[PROTOCOL] Creating CHALLENGE: version=0x%04x, type=0x%04x, length=%u, seq=%u\n",
                       challenge->header.version, challenge->header.message_type, 
                       challenge->header.length, challenge->header.sequence_num);
                
                /* Fill with test data */
                memset(challenge->nonce, 0x42, 32);
                memset(challenge->mcu_attestation, 0x43, 64);
                memset(challenge->signature, 0x44, 64);
                
                *out_len = sizeof(msg_challenge_t);
                
                /* Debug: print response bytes */
                fprintf(stderr, "[PROTOCOL] Response header bytes: ");
                for (size_t i = 0; i < sizeof(protocol_header_t); i++) {
                    fprintf(stderr, "%02x ", out_buf[i]);
                }
                fprintf(stderr, "\n");
                
                return MCU_ROT_SUCCESS;
            }
            break;
            
        case MSG_TYPE_CLOSE_SESSION:
            fprintf(stderr, "[PROTOCOL] Processing CLOSE_SESSION message\n");
            /* Create SESSION_CLOSED response */
            if (*out_len >= sizeof(protocol_header_t)) {
                protocol_header_t *response = (protocol_header_t *)out_buf;
                memcpy(response->magic, PROTOCOL_MAGIC, 4);
                response->version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
                response->message_type = MSG_TYPE_SESSION_CLOSED;
                response->length = 0;
                response->sequence_num = header.sequence_num + 1;
                
                *out_len = sizeof(protocol_header_t);
                return MCU_ROT_SUCCESS;
            }
            break;
            
        case MSG_TYPE_KEY_REQUEST:
            fprintf(stderr, "[PROTOCOL] Processing KEY_REQUEST message\n");
            return handle_key_request(in_buf, in_len, out_buf, out_len);
            
        default:
            fprintf(stderr, "[PROTOCOL] Unsupported message type: 0x%04X\n", header.message_type);
            /* Create ERROR response */
            if (*out_len >= sizeof(msg_error_t)) {
                msg_error_t *error = (msg_error_t *)out_buf;
                memcpy(error->header.magic, PROTOCOL_MAGIC, 4);
                error->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
                error->header.message_type = MSG_TYPE_ERROR;
                error->header.length = sizeof(msg_error_t) - sizeof(protocol_header_t);
                error->header.sequence_num = header.sequence_num + 1;
                error->error_code = ERR_UNSUPPORTED;
                snprintf((char *)error->error_details, sizeof(error->error_details),
                        "Message type 0x%04X not implemented", header.message_type);
                
                *out_len = sizeof(msg_error_t);
                return MCU_ROT_SUCCESS;
            }
    }
    
    return MCU_ROT_ERROR_BUFFER_TOO_SMALL;
}

mcu_rot_status_t protocol_close_session(uint32_t session_id) {
    fprintf(stderr, "[PROTOCOL] Closing session %u (stub)\n", session_id);
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t protocol_get_session_info(uint32_t session_id, session_info_t *info) {
    (void)session_id;
    if (!info) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* Return dummy session info */
    info->session_id = session_id;
    memset(info->session_key, 0xAA, MCU_ROT_KEY_SIZE);
    memset(info->mac_key, 0xBB, MCU_ROT_KEY_SIZE);
    info->created_time = 1000000;
    info->last_activity = 1000100;
    info->message_count = 5;
    
    return MCU_ROT_SUCCESS;
}

static mcu_rot_status_t handle_key_request(const uint8_t *message, size_t message_len,
                                          uint8_t *out_buf, size_t *out_len) {
    if (!message || !out_buf || !out_len) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (message_len < sizeof(msg_key_request_t)) {
        fprintf(stderr, "[PROTOCOL] KEY_REQUEST message too short: %zu bytes\n", message_len);
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (*out_len < sizeof(msg_key_response_t)) {
        fprintf(stderr, "[PROTOCOL] Output buffer too small for KEY_RESPONSE\n");
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    const msg_key_request_t *request = (const msg_key_request_t *)message;
    msg_key_response_t *response = (msg_key_response_t *)out_buf;
    
    fprintf(stderr, "[PROTOCOL] KEY_REQUEST: quote_type=%u, quote_length=%u, collateral_length=%u\n",
           request->quote_type, request->quote_length, request->collateral_length);
    
    /* Validate message length includes quote and collateral */
    size_t expected_len = sizeof(msg_key_request_t) + request->quote_length + request->collateral_length;
    if (message_len < expected_len) {
        fprintf(stderr, "[PROTOCOL] Message too short: got %zu, need %zu\n", 
               message_len, expected_len);
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* Extract quote and collateral from message */
    const uint8_t *quote = message + sizeof(msg_key_request_t);
    const uint8_t *collateral = NULL;
    if (request->collateral_length > 0) {
        collateral = quote + request->quote_length;
        fprintf(stderr, "[PROTOCOL] Using collateral data (%u bytes)\n", request->collateral_length);
    } else {
        fprintf(stderr, "[PROTOCOL] No collateral provided\n");
    }
    
    /* Validate the quote with collateral */
    quote_validation_result_t validation_result;
    mcu_rot_status_t status;
    
    #ifdef USE_RUST_CRYPTO
    /* Use DCAP validation with collateral */
    status = validate_dcap_quote(quote, request->quote_length, 
                                collateral, request->collateral_length, 
                                &validation_result);
    #else
    /* Use stub validation (no collateral support) */
    status = validate_quote(request->quote_type, quote, 
                           request->quote_length, &validation_result);
    #endif
    
    if (status != MCU_ROT_SUCCESS) {
        fprintf(stderr, "[PROTOCOL] Quote validation failed: %d\n", status);
        /* Return error response */
        msg_error_t *error = (msg_error_t *)out_buf;
        memcpy(error->header.magic, PROTOCOL_MAGIC, 4);
        error->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
        error->header.message_type = MSG_TYPE_ERROR;
        error->header.length = sizeof(msg_error_t) - sizeof(protocol_header_t);
        error->header.sequence_num = request->header.sequence_num + 1;
        error->error_code = ERR_INVALID_QUOTE;
        snprintf((char *)error->error_details, sizeof(error->error_details),
                "Quote validation failed");
        
        *out_len = sizeof(msg_error_t);
        return MCU_ROT_SUCCESS;
    }
    
    if (!validation_result.valid) {
        fprintf(stderr, "[PROTOCOL] Quote validation result: invalid\n");
        /* Return error response */
        msg_error_t *error = (msg_error_t *)out_buf;
        memcpy(error->header.magic, PROTOCOL_MAGIC, 4);
        error->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
        error->header.message_type = MSG_TYPE_ERROR;
        error->header.length = sizeof(msg_error_t) - sizeof(protocol_header_t);
        error->header.sequence_num = request->header.sequence_num + 1;
        error->error_code = ERR_INVALID_QUOTE;
        snprintf((char *)error->error_details, sizeof(error->error_details),
                "Quote is invalid");
        
        *out_len = sizeof(msg_error_t);
        return MCU_ROT_SUCCESS;
    }
    
    fprintf(stderr, "[PROTOCOL] Quote validation successful, deriving key...\n");
    
    /* Get device root key */
    uint8_t device_root_key[32];
    status = get_device_root_key(device_root_key);
    if (status != MCU_ROT_SUCCESS) {
        fprintf(stderr, "[PROTOCOL] Failed to get device root key: %d\n", status);
        /* Return error response */
        msg_error_t *error = (msg_error_t *)out_buf;
        memcpy(error->header.magic, PROTOCOL_MAGIC, 4);
        error->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
        error->header.message_type = MSG_TYPE_ERROR;
        error->header.length = sizeof(msg_error_t) - sizeof(protocol_header_t);
        error->header.sequence_num = request->header.sequence_num + 1;
        error->error_code = ERR_INTERNAL;
        snprintf((char *)error->error_details, sizeof(error->error_details),
                "Device root key unavailable");
        
        *out_len = sizeof(msg_error_t);
        return MCU_ROT_SUCCESS;
    }
    
    /* Prepare key_id structure */
    key_id_t key_id;
    memcpy(key_id.id, request->key_id, 16);
    key_id.usage_flags = 0x01; /* Default usage */
    key_id.algorithm = 0x01;   /* HKDF-SHA256 */
    
    /* Derive key using validated TEE identity */
    uint8_t derived_key[32];
    status = hkdf_derive_tee_key(device_root_key, &validation_result.identity, 
                               &key_id, request->nonce, derived_key);
    
    if (status != MCU_ROT_SUCCESS) {
        fprintf(stderr, "[PROTOCOL] Key derivation failed: %d\n", status);
        /* Return error response */
        msg_error_t *error = (msg_error_t *)out_buf;
        memcpy(error->header.magic, PROTOCOL_MAGIC, 4);
        error->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
        error->header.message_type = MSG_TYPE_ERROR;
        error->header.length = sizeof(msg_error_t) - sizeof(protocol_header_t);
        error->header.sequence_num = request->header.sequence_num + 1;
        error->error_code = ERR_INTERNAL;
        snprintf((char *)error->error_details, sizeof(error->error_details),
                "Key derivation failed");
        
        *out_len = sizeof(msg_error_t);
        return MCU_ROT_SUCCESS;
    }
    
    /* Create successful response */
    memcpy(response->header.magic, PROTOCOL_MAGIC, 4);
    response->header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
    response->header.message_type = MSG_TYPE_KEY_RESPONSE;
    response->header.length = sizeof(msg_key_response_t) - sizeof(protocol_header_t);
    response->header.sequence_num = request->header.sequence_num + 1;
    
    /* For now, return the derived key directly (in production, this would be encrypted) */
    memcpy(response->encrypted_key, derived_key, 32);
    memset(response->encrypted_key + 32, 0, 16); /* Pad to 48 bytes */
    
    /* Create metadata containing TEE identity info */
    memcpy(response->key_metadata, validation_result.identity.mrenclave, 32);
    
    /* Compute HMAC over the response */
    uint8_t hmac_key[32] = {0xAA}; /* Mock HMAC key */
    status = hmac_sha256(hmac_key, 32, response->encrypted_key, 48, response->hmac);
    if (status != MCU_ROT_SUCCESS) {
        fprintf(stderr, "[PROTOCOL] HMAC computation failed\n");
        /* Return error but continue */
        memset(response->hmac, 0, 32);
    }
    
    *out_len = sizeof(msg_key_response_t);
    
    fprintf(stderr, "[PROTOCOL] KEY_RESPONSE created successfully (%zu bytes)\n", *out_len);
    return MCU_ROT_SUCCESS;
}