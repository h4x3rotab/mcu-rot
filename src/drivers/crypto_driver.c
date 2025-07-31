#include <stdio.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE

mcu_rot_status_t crypto_driver_init(void) {
    printf("[CRYPTO_DRV] Hardware crypto driver initialized (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t crypto_driver_self_test(void) {
    printf("[CRYPTO_DRV] Self-test passed (emulated)\n");
    return MCU_ROT_SUCCESS;
}

#else

/* Hardware crypto driver implementation for LPC55S6x would go here */

#endif /* EMULATION_MODE */