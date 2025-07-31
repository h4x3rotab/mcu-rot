#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "protocol.h"

void test_protocol_init() {
    printf("Testing protocol_init...\n");
    mcu_rot_status_t status = protocol_init();
    assert(status == MCU_ROT_SUCCESS);
    printf("✓ protocol_init passed\n");
}

void test_hello_message() {
    printf("Testing HELLO message processing...\n");
    
    msg_hello_t hello;
    uint8_t response[512];
    size_t response_len = sizeof(response);
    
    // Prepare HELLO message
    memcpy(hello.header.magic, PROTOCOL_MAGIC, 4);
    hello.header.version = (PROTOCOL_VERSION_MAJOR << 8) | PROTOCOL_VERSION_MINOR;
    hello.header.message_type = MSG_TYPE_HELLO;
    hello.header.length = sizeof(msg_hello_t) - sizeof(protocol_header_t);
    hello.header.sequence_num = 1;
    hello.client_version = 0x0100;
    memset(hello.supported_features, 0, sizeof(hello.supported_features));
    
    // Process message
    mcu_rot_status_t status = protocol_process_message(
        (uint8_t *)&hello, sizeof(hello),
        response, &response_len
    );
    
    assert(status == MCU_ROT_SUCCESS);
    assert(response_len == sizeof(msg_challenge_t));
    
    // Verify response
    msg_challenge_t *challenge = (msg_challenge_t *)response;
    assert(memcmp(challenge->header.magic, PROTOCOL_MAGIC, 4) == 0);
    assert(challenge->header.message_type == MSG_TYPE_CHALLENGE);
    
    printf("✓ HELLO message processing passed\n");
}

void test_invalid_message() {
    printf("Testing invalid message handling...\n");
    
    uint8_t invalid_msg[16];
    uint8_t response[512];
    size_t response_len = sizeof(response);
    
    // Create invalid message (bad magic)
    memset(invalid_msg, 0xFF, sizeof(invalid_msg));
    
    mcu_rot_status_t status = protocol_process_message(
        invalid_msg, sizeof(invalid_msg),
        response, &response_len
    );
    
    assert(status == MCU_ROT_ERROR_INVALID_PARAM);
    
    printf("✓ Invalid message handling passed\n");
}

int main() {
    printf("=== MCU-RoT Protocol Tests ===\n");
    
    test_protocol_init();
    test_hello_message();
    test_invalid_message();
    
    printf("\nAll protocol tests passed!\n");
    return 0;
}