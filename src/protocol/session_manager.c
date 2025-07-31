#include "protocol.h"
#include "crypto_ops.h"
#include <string.h>
#include <stdio.h>

#define MAX_SESSIONS 16

typedef struct {
    bool active;
    session_info_t info;
} session_entry_t;

static session_entry_t g_sessions[MAX_SESSIONS];
static uint32_t g_next_session_id = 1000;

mcu_rot_status_t session_manager_init(void) {
    memset(g_sessions, 0, sizeof(g_sessions));
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t session_create(const tee_identity_t *peer_identity,
                               uint32_t *session_id) {
    if (!peer_identity || !session_id) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* Find free slot */
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (!g_sessions[i].active) {
            g_sessions[i].active = true;
            g_sessions[i].info.session_id = g_next_session_id++;
            g_sessions[i].info.peer_identity = *peer_identity;
            g_sessions[i].info.created_time = 0; /* TODO: Add timestamp */
            g_sessions[i].info.last_activity = 0;
            g_sessions[i].info.message_count = 0;
            
            /* Generate session keys */
            get_random_bytes(g_sessions[i].info.session_key, MCU_ROT_KEY_SIZE);
            get_random_bytes(g_sessions[i].info.mac_key, MCU_ROT_KEY_SIZE);
            
            *session_id = g_sessions[i].info.session_id;
            printf("[SESSION] Created session %u\n", *session_id);
            return MCU_ROT_SUCCESS;
        }
    }
    
    return MCU_ROT_ERROR_INTERNAL;
}

mcu_rot_status_t session_get(uint32_t session_id, session_info_t **info) {
    if (!info) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (g_sessions[i].active && 
            g_sessions[i].info.session_id == session_id) {
            *info = &g_sessions[i].info;
            return MCU_ROT_SUCCESS;
        }
    }
    
    return MCU_ROT_ERROR_INVALID_SESSION;
}

mcu_rot_status_t session_close(uint32_t session_id) {
    for (int i = 0; i < MAX_SESSIONS; i++) {
        if (g_sessions[i].active && 
            g_sessions[i].info.session_id == session_id) {
            /* Clear session data */
            secure_zero(&g_sessions[i], sizeof(session_entry_t));
            printf("[SESSION] Closed session %u\n", session_id);
            return MCU_ROT_SUCCESS;
        }
    }
    
    return MCU_ROT_ERROR_INVALID_SESSION;
}