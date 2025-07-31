#include <stdio.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE

mcu_rot_status_t uart_init(uint32_t baudrate) {
    (void)baudrate;
    printf("[UART] Initialized (stdio mode)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t uart_send(const uint8_t *data, size_t len) {
    if (!data || len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    fwrite(data, 1, len, stdout);
    fflush(stdout);
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t uart_receive(uint8_t *data, size_t max_len, size_t *actual_len) {
    if (!data || !actual_len || max_len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    *actual_len = fread(data, 1, max_len, stdin);
    return MCU_ROT_SUCCESS;
}

#else

/* Hardware UART implementation would go here */

#endif /* EMULATION_MODE */