#include <stdio.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE

mcu_rot_status_t memory_protection_init(void) {
    printf("[MEM_PROTECT] Initializing memory protection (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t memory_protection_configure_mpu(void) {
    printf("[MEM_PROTECT] Configuring MPU regions (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t memory_protection_configure_trustzone(void) {
    printf("[MEM_PROTECT] Configuring TrustZone (emulated)\n");
    return MCU_ROT_SUCCESS;
}

#else

mcu_rot_status_t memory_protection_init(void) {
    /* TODO: Initialize memory protection on LPC55S6x */
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t memory_protection_configure_mpu(void) {
    /* TODO: Configure MPU regions */
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t memory_protection_configure_trustzone(void) {
    /* TODO: Configure TrustZone-M SAU and IDAU */
    return MCU_ROT_SUCCESS;
}

#endif /* EMULATION_MODE */