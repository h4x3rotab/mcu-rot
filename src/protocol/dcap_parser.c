#include "protocol.h"
#include <string.h>
#include <stdio.h>

/* Intel DCAP quote parsing implementation */

mcu_rot_status_t dcap_parse_quote_header(const uint8_t *quote, size_t len,
                                         void *header_out) {
    if (!quote || !header_out || len < 48) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[DCAP] Parsing quote header\n");
    
    /* Copy basic header fields */
    memcpy(header_out, quote, 48);
    #else
    /* TODO: Implement real DCAP quote header parsing */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t dcap_parse_report_body(const uint8_t *quote, size_t len,
                                        tee_identity_t *identity) {
    if (!quote || !identity || len < 432) { /* Min size for quote with report */
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[DCAP] Parsing report body\n");
    
    /* Report body starts at offset 48 */
    const uint8_t *report_body = quote + 48;
    
    /* Extract measurements (simplified offsets) */
    memcpy(identity->mrenclave, report_body + 64, 32);
    memcpy(identity->mrsigner, report_body + 128, 32);
    
    /* Extract ISV info (at offset 304) */
    identity->isv_prod_id = *(uint16_t *)(report_body + 304);
    identity->isv_svn = *(uint16_t *)(report_body + 306);
    
    printf("[DCAP] Extracted MRENCLAVE: %02x%02x...\n",
           identity->mrenclave[0], identity->mrenclave[1]);
    #else
    /* TODO: Implement real DCAP report body parsing */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t dcap_verify_signature(const uint8_t *quote, size_t quote_len,
                                       const uint8_t *cert_chain, size_t cert_len) {
    if (!quote || !cert_chain || quote_len < 436 || cert_len == 0) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[DCAP] Verifying quote signature (stub)\n");
    
    /* In real implementation:
     * 1. Parse certificate chain
     * 2. Verify chain up to Intel root
     * 3. Extract QE public key
     * 4. Verify quote signature with QE key
     */
    
    /* Stub: Accept all quotes for now */
    return MCU_ROT_SUCCESS;
    #else
    /* TODO: Implement real signature verification */
    return MCU_ROT_ERROR_NOT_SUPPORTED;
    #endif
}