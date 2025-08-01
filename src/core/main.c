#include <stdio.h>
#include <string.h>
#include "mcu_rot_types.h"
#include "crypto_ops.h"
#include "protocol.h"

#ifdef EMULATION_MODE
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#endif

static volatile bool g_running = true;
static uint8_t g_rx_buffer[32768];  // Increased for DCAP quotes with collateral (18KB+)
static uint8_t g_tx_buffer[32768];

#ifdef EMULATION_MODE
static void signal_handler(int sig) {
    (void)sig;
    g_running = false;
}
#endif

static void log_message(const char *msg, int level) {
    const char *level_str[] = {"ERROR", "WARN", "INFO", "DEBUG"};
    if (level < 0 || level > 3) level = 2;
    fprintf(stderr, "[%s] %s\n", level_str[level], msg);
}

static void tamper_handler(uint32_t tamper_flags) {
    char msg[128];
    snprintf(msg, sizeof(msg), "TAMPER DETECTED: flags=0x%08X", tamper_flags);
    log_message(msg, 0);
    
    secure_zero(g_rx_buffer, sizeof(g_rx_buffer));
    secure_zero(g_tx_buffer, sizeof(g_tx_buffer));
    
    while (1) {
        #ifdef EMULATION_MODE
        exit(1);
        #endif
    }
}

int main(void) {
    mcu_rot_status_t status;
    
    #ifdef EMULATION_MODE
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    log_message("MCU-RoT starting in EMULATION MODE", 2);
    #else
    log_message("MCU-RoT starting", 2);
    #endif
    
    status = crypto_init();
    if (status != MCU_ROT_SUCCESS) {
        log_message("Failed to initialize crypto subsystem", 0);
        return -1;
    }
    
    status = crypto_self_test();
    if (status != MCU_ROT_SUCCESS) {
        log_message("Crypto self-test failed", 0);
        tamper_handler(0x01);
    }
    
    status = protocol_init();
    if (status != MCU_ROT_SUCCESS) {
        log_message("Failed to initialize protocol handler", 0);
        return -1;
    }
    
    log_message("MCU-RoT initialized successfully", 2);
    
    while (g_running) {
        size_t rx_len = 0;
        size_t tx_len = sizeof(g_tx_buffer);
        
        #ifdef EMULATION_MODE
        rx_len = fread(g_rx_buffer, 1, sizeof(protocol_header_t), stdin);
        if (rx_len == sizeof(protocol_header_t)) {
            protocol_header_t *hdr = (protocol_header_t *)g_rx_buffer;
            fprintf(stderr, "[MAIN] Received header: magic=%.4s, length=%u\n", hdr->magic, hdr->length);
            
            if (hdr->length > 0 && hdr->length < sizeof(g_rx_buffer) - sizeof(protocol_header_t)) {
                size_t payload_len = fread(g_rx_buffer + sizeof(protocol_header_t), 
                                         1, hdr->length, stdin);
                fprintf(stderr, "[MAIN] Read payload: %zu bytes (expected %u)\n", payload_len, hdr->length);
                if (payload_len == hdr->length) {
                    rx_len += payload_len;
                }
            }
        } else if (rx_len == 0 && feof(stdin)) {
            fprintf(stderr, "[MAIN] EOF reached, exiting\n");
            break;
        } else if (rx_len > 0) {
            fprintf(stderr, "[MAIN] Incomplete header received: %zu bytes\n", rx_len);
        }
        #else
        #endif
        
        if (rx_len > 0) {
            status = protocol_process_message(g_rx_buffer, rx_len, g_tx_buffer, &tx_len);
            
            if (status == MCU_ROT_SUCCESS && tx_len > 0) {
                #ifdef EMULATION_MODE
                fwrite(g_tx_buffer, 1, tx_len, stdout);
                fflush(stdout);
                #else
                #endif
            }
        }
        
        #ifdef EMULATION_MODE
        usleep(1000);
        #endif
    }
    
    log_message("MCU-RoT shutting down", 2);
    return 0;
}