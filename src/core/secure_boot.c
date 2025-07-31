#include <stdio.h>
#include "mcu_rot_types.h"

#ifdef EMULATION_MODE

mcu_rot_status_t secure_boot_init(void) {
    printf("[SECURE_BOOT] Initializing secure boot (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t secure_boot_verify_image(const uint8_t *image, size_t size) {
    (void)image;
    (void)size;
    printf("[SECURE_BOOT] Image verification (emulated)\n");
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t secure_boot_lock_debug(void) {
    printf("[SECURE_BOOT] Debug interface locked (emulated)\n");
    return MCU_ROT_SUCCESS;
}

#else

mcu_rot_status_t secure_boot_init(void) {
    /* TODO: Initialize secure boot on LPC55S6x */
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t secure_boot_verify_image(const uint8_t *image, size_t size) {
    /* TODO: Verify image signature using ROM API */
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t secure_boot_lock_debug(void) {
    /* TODO: Disable debug ports */
    return MCU_ROT_SUCCESS;
}

#endif /* EMULATION_MODE */