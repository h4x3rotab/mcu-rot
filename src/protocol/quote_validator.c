#include "protocol.h"
#include <string.h>
#include <stdio.h>

#ifdef USE_RUST_CRYPTO
#include "rust_crypto.h"
/* Forward declaration for DCAP validation function */
extern mcu_rot_status_t validate_dcap_quote(const uint8_t *quote, size_t quote_len,
                                           const uint8_t *collateral, size_t collateral_len,
                                           quote_validation_result_t *result);
#endif

/* Simplified SGX quote structure for validation */
typedef struct {
    uint16_t version;
    uint16_t sign_type;
    uint32_t epid_group_id;
    uint16_t qe_svn;
    uint16_t pce_svn;
    uint32_t xeid;
    uint8_t basename[32];
    uint8_t report_body[384];
} sgx_quote_header_t;

mcu_rot_status_t validate_sgx_quote(const uint8_t *quote, size_t quote_len,
                                   quote_validation_result_t *result) {
    if (!quote || !result || quote_len < sizeof(sgx_quote_header_t)) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[QUOTE] Validating SGX quote (%zu bytes)\n", quote_len);
    
    /* Parse quote header */
    sgx_quote_header_t *header = (sgx_quote_header_t *)quote;
    
    /* Basic validation */
    if (header->version != 3) {
        printf("[QUOTE] Invalid quote version: %d\n", header->version);
        return MCU_ROT_ERROR_QUOTE_INVALID;
    }
    
    /* Extract identity from report body (simplified) */
    /* Report body contains MRENCLAVE at offset 64, MRSIGNER at offset 128 */
    uint8_t *report_body = header->report_body;
    memcpy(result->identity.mrenclave, report_body + 64, 32);
    memcpy(result->identity.mrsigner, report_body + 128, 32);
    
    /* Stub values for ISV info */
    result->identity.isv_prod_id = 1;
    result->identity.isv_svn = 1;
    
    result->valid = true;
    result->tee_type = TEE_TYPE_SGX;
    result->timestamp = 0; /* TODO: Extract from quote */
    result->tcb_status = 0; /* TODO: Validate TCB */
    
    printf("[QUOTE] Quote validated successfully\n");
    #else
    /* TODO: Implement real quote validation */
    #endif
    
    return MCU_ROT_SUCCESS;
}

mcu_rot_status_t validate_tdx_quote(const uint8_t *quote, size_t quote_len,
                                   quote_validation_result_t *result) {
    if (!quote || !result || quote_len < 48) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    #ifdef EMULATION_MODE
    printf("[QUOTE] TDX quote validation not yet implemented\n");
    return MCU_ROT_ERROR_NOT_SUPPORTED;
    #else
    /* TODO: Implement TDX quote validation */
    return MCU_ROT_ERROR_NOT_SUPPORTED;
    #endif
}

mcu_rot_status_t validate_quote(uint32_t quote_type,
                               const uint8_t *quote, size_t quote_len,
                               quote_validation_result_t *result) {
    #ifdef USE_RUST_CRYPTO
    /* Use Rust DCAP validation for production-quality verification */
    fprintf(stderr, "[QUOTE] Using Rust DCAP validation for quote type %u\n", quote_type);
    return validate_dcap_quote(quote, quote_len, NULL, 0, result);
    #else
    /* Use stub validation for emulation */
    switch (quote_type) {
        case TEE_TYPE_SGX:
            return validate_sgx_quote(quote, quote_len, result);
        case TEE_TYPE_TDX:
            return validate_tdx_quote(quote, quote_len, result);
        default:
            fprintf(stderr, "[QUOTE] Unknown quote type: %u\n", quote_type);
            return MCU_ROT_ERROR_NOT_SUPPORTED;
    }
    #endif
}