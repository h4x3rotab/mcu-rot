#include "protocol.h"
#include <string.h>
#include <stdio.h>

mcu_rot_status_t parse_header(const uint8_t *buf, size_t len, protocol_header_t *header) {
    if (!buf || !header || len < sizeof(protocol_header_t)) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    memcpy(header, buf, sizeof(protocol_header_t));
    
    /* Debug: print raw bytes */
    fprintf(stderr, "[PARSER] Raw header bytes: ");
    for (size_t i = 0; i < sizeof(protocol_header_t); i++) {
        fprintf(stderr, "%02x ", buf[i]);
    }
    fprintf(stderr, "\n");
    
    fprintf(stderr, "[PARSER] Parsed - Magic: %.4s, Version: 0x%04x, Type: 0x%04x, Length: %u, Seq: %u\n",
           header->magic, header->version, header->message_type, header->length, header->sequence_num);
    
    /* Validate magic */
    if (memcmp(header->magic, PROTOCOL_MAGIC, 4) != 0) {
        fprintf(stderr, "[PARSER] Invalid magic: %c%c%c%c\n",
               header->magic[0], header->magic[1], 
               header->magic[2], header->magic[3]);
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    /* Validate version */
    uint8_t major = (header->version >> 8) & 0xFF;
    uint8_t minor = header->version & 0xFF;
    if (major != PROTOCOL_VERSION_MAJOR) {
        fprintf(stderr, "[PARSER] Unsupported version: %d.%d\n", major, minor);
        return MCU_ROT_ERROR_NOT_SUPPORTED;
    }
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t validate_message(const uint8_t *buf, size_t len) {
    protocol_header_t header;
    mcu_rot_status_t status;
    
    status = parse_header(buf, len, &header);
    if (status != MCU_ROT_SUCCESS) {
        return status;
    }
    
    /* Check total length */
    size_t total_len = sizeof(protocol_header_t) + header.length;
    if (len < total_len) {
        fprintf(stderr, "[PARSER] Message truncated: expected %zu, got %zu\n", total_len, len);
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t serialize_message(const void *msg, size_t msg_size,
                                  uint8_t *buf, size_t *buf_len) {
    if (!msg || !buf || !buf_len || msg_size == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if (*buf_len < msg_size) {
        *buf_len = msg_size;
        return MCU_ROT_ERROR_BUFFER_TOO_SMALL;
    }
    
    memcpy(buf, msg, msg_size);
    *buf_len = msg_size;
    
    return MCU_ROT_SUCCESS;
}