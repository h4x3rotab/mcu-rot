#include "protocol.h"
#include <stdio.h>
#include <string.h>

/* External functions */
extern mcu_rot_status_t session_manager_init(void);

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