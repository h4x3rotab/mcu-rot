use std::os::raw::{c_int, c_uchar, c_uint};
use std::slice;

// Re-export main modules
pub mod dcap_verification;
pub mod crypto_ops;
pub mod types;

use dcap_verification::*;
use crypto_ops::*;
use types::*;

// C-compatible error codes matching MCU-RoT
pub const MCU_ROT_SUCCESS: c_int = 0;
pub const MCU_ROT_ERROR_INVALID_PARAM: c_int = 1;
pub const MCU_ROT_ERROR_QUOTE_INVALID: c_int = 3;
pub const MCU_ROT_ERROR_QUOTE_EXPIRED: c_int = 4;
pub const MCU_ROT_ERROR_CRYPTO_FAIL: c_int = 2;
pub const MCU_ROT_ERROR_INTERNAL: c_int = 10;

// C-compatible structures
#[repr(C)]
pub struct CTeeIdentity {
    pub mrenclave: [c_uchar; 32],
    pub mrsigner: [c_uchar; 32],
    pub isv_prod_id: u16,
    pub isv_svn: u16,
}

#[repr(C)]
pub struct CQuoteValidationResult {
    pub valid: c_int,  // 1 for true, 0 for false
    pub tee_type: c_uint,
    pub identity: CTeeIdentity,
    pub timestamp: u64,
    pub tcb_status: c_uint,
}

/// Initialize the Rust crypto library
#[no_mangle]
pub extern "C" fn rust_crypto_init() -> c_int {
    // Initialize logging if needed
    #[cfg(feature = "std")]
    {
        // Simple logger setup for debugging
        if std::env::var("RUST_LOG").is_err() {
            std::env::set_var("RUST_LOG", "info");
        }
    }
    
    MCU_ROT_SUCCESS
}

/// Validate DCAP quote and extract TEE identity
#[no_mangle]
pub extern "C" fn rust_validate_dcap_quote(
    quote: *const c_uchar,
    quote_len: usize,
    collateral: *const c_uchar,
    collateral_len: usize,
    result: *mut CQuoteValidationResult,
) -> c_int {
    if quote.is_null() || result.is_null() || quote_len == 0 {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    // Convert C pointers to Rust slices
    let quote_slice = unsafe { slice::from_raw_parts(quote, quote_len) };
    let collateral_slice = if collateral.is_null() || collateral_len == 0 {
        None
    } else {
        Some(unsafe { slice::from_raw_parts(collateral, collateral_len) })
    };
    
    // Validate the quote
    match validate_quote_internal(quote_slice, collateral_slice) {
        Ok(validation_result) => {
            // Convert Rust result to C structure
            unsafe {
                (*result).valid = if validation_result.valid { 1 } else { 0 };
                (*result).tee_type = validation_result.tee_type;
                (*result).identity.mrenclave = validation_result.identity.mrenclave;
                (*result).identity.mrsigner = validation_result.identity.mrsigner;
                (*result).identity.isv_prod_id = validation_result.identity.isv_prod_id;
                (*result).identity.isv_svn = validation_result.identity.isv_svn;
                (*result).timestamp = validation_result.timestamp;
                (*result).tcb_status = validation_result.tcb_status;
            }
            MCU_ROT_SUCCESS
        }
        Err(e) => {
            eprintln!("Quote validation error: {:?}", e);
            match e {
                QuoteValidationError::InvalidQuote => MCU_ROT_ERROR_QUOTE_INVALID,
                QuoteValidationError::ExpiredQuote => MCU_ROT_ERROR_QUOTE_EXPIRED,
                QuoteValidationError::CryptoError => MCU_ROT_ERROR_CRYPTO_FAIL,
                _ => MCU_ROT_ERROR_INTERNAL,
            }
        }
    }
}

/// Derive TEE-specific key using HKDF
#[no_mangle]
pub extern "C" fn rust_derive_tee_key(
    master_key: *const c_uchar,
    master_key_len: usize,
    identity: *const CTeeIdentity,
    key_id: *const c_uchar,
    key_id_len: usize,
    nonce: *const c_uchar,
    nonce_len: usize,
    output_key: *mut c_uchar,
    output_len: usize,
) -> c_int {
    if master_key.is_null() || identity.is_null() || key_id.is_null() || 
       nonce.is_null() || output_key.is_null() {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if output_len != 32 {  // Expected 256-bit key
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    // Convert C data to Rust
    let master_key_slice = unsafe { slice::from_raw_parts(master_key, master_key_len) };
    let key_id_slice = unsafe { slice::from_raw_parts(key_id, key_id_len) };
    let nonce_slice = unsafe { slice::from_raw_parts(nonce, nonce_len) };
    let output_slice = unsafe { slice::from_raw_parts_mut(output_key, output_len) };
    
    let tee_identity = unsafe {
        TeeIdentity {
            mrenclave: (*identity).mrenclave,
            mrsigner: (*identity).mrsigner,
            isv_prod_id: (*identity).isv_prod_id,
            isv_svn: (*identity).isv_svn,
        }
    };
    
    match derive_tee_key_internal(
        master_key_slice,
        &tee_identity,
        key_id_slice,
        nonce_slice,
        output_slice,
    ) {
        Ok(_) => MCU_ROT_SUCCESS,
        Err(_) => MCU_ROT_ERROR_CRYPTO_FAIL,
    }
}

/// Compute HMAC-SHA256
#[no_mangle]
pub extern "C" fn rust_hmac_sha256(
    key: *const c_uchar,
    key_len: usize,
    data: *const c_uchar,
    data_len: usize,
    output: *mut c_uchar,
    output_len: usize,
) -> c_int {
    if key.is_null() || data.is_null() || output.is_null() {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if output_len < 32 {  // SHA256 output is 32 bytes
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    let key_slice = unsafe { slice::from_raw_parts(key, key_len) };
    let data_slice = unsafe { slice::from_raw_parts(data, data_len) };
    let output_slice = unsafe { slice::from_raw_parts_mut(output, 32) };
    
    match compute_hmac_sha256(key_slice, data_slice, output_slice) {
        Ok(_) => MCU_ROT_SUCCESS,
        Err(_) => MCU_ROT_ERROR_CRYPTO_FAIL,
    }
}

/// AES-256-GCM encryption
#[no_mangle]
pub extern "C" fn rust_aes_gcm_encrypt(
    key: *const c_uchar,
    iv: *const c_uchar,
    aad: *const c_uchar,
    aad_len: usize,
    plaintext: *const c_uchar,
    plaintext_len: usize,
    ciphertext: *mut c_uchar,
    tag: *mut c_uchar,
) -> c_int {
    if key.is_null() || iv.is_null() || tag.is_null() {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if plaintext_len > 0 && (plaintext.is_null() || ciphertext.is_null()) {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    let key_slice = unsafe { slice::from_raw_parts(key, 32) };  // AES-256
    let iv_slice = unsafe { slice::from_raw_parts(iv, 12) };   // 96-bit IV
    let aad_slice = if aad.is_null() || aad_len == 0 {
        &[]
    } else {
        unsafe { slice::from_raw_parts(aad, aad_len) }
    };
    
    let plaintext_slice = if plaintext_len == 0 {
        &[]
    } else {
        unsafe { slice::from_raw_parts(plaintext, plaintext_len) }
    };
    
    let ciphertext_slice = if plaintext_len == 0 {
        &mut []
    } else {
        unsafe { slice::from_raw_parts_mut(ciphertext, plaintext_len) }
    };
    
    let tag_slice = unsafe { slice::from_raw_parts_mut(tag, 16) };  // 128-bit tag
    
    match aes_gcm_encrypt_internal(
        key_slice,
        iv_slice,
        aad_slice,
        plaintext_slice,
        ciphertext_slice,
        tag_slice,
    ) {
        Ok(_) => MCU_ROT_SUCCESS,
        Err(_) => MCU_ROT_ERROR_CRYPTO_FAIL,
    }
}

/// Compute SHA256 hash
#[no_mangle]
pub extern "C" fn rust_sha256(
    data: *const c_uchar,
    data_len: usize,
    output: *mut c_uchar,
    output_len: usize,
) -> c_int {
    if data.is_null() || output.is_null() {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if output_len < 32 {  // SHA256 output is 32 bytes
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    let data_slice = unsafe { slice::from_raw_parts(data, data_len) };
    let output_slice = unsafe { slice::from_raw_parts_mut(output, 32) };
    
    match compute_sha256(data_slice, output_slice) {
        Ok(_) => MCU_ROT_SUCCESS,
        Err(_) => MCU_ROT_ERROR_CRYPTO_FAIL,
    }
}

/// Get device root key (PUF-derived)
#[no_mangle]
pub extern "C" fn rust_get_device_root_key(
    output: *mut c_uchar,
    output_len: usize,
) -> c_int {
    if output.is_null() {
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    if output_len < 32 {  // Key is 32 bytes
        return MCU_ROT_ERROR_INVALID_PARAM;
    }
    
    let output_slice = unsafe { slice::from_raw_parts_mut(output, 32) };
    
    match get_device_root_key_internal(output_slice) {
        Ok(_) => MCU_ROT_SUCCESS,
        Err(_) => MCU_ROT_ERROR_CRYPTO_FAIL,
    }
}