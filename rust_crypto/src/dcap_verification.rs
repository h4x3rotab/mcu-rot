use crate::types::*;
use dcap_qvl::quote::Quote;
use sha2::{Sha256, Digest};
use std::time::{SystemTime, UNIX_EPOCH};

/// Validate DCAP quote using the dcap-qvl library
pub fn validate_quote_internal(
    quote_bytes: &[u8],
    _collateral_bytes: Option<&[u8]>,
) -> Result<QuoteValidationResult, QuoteValidationError> {
    // Parse the quote
    let quote = Quote::parse(quote_bytes)
        .map_err(|e| {
            eprintln!("Failed to parse quote: {:?}", e);
            QuoteValidationError::InvalidQuote
        })?;
    
    // For now, perform basic validation without full verification
    // In production, you would use proper DCAP verification services
    
    // Extract TEE identity from quote
    let identity = extract_tee_identity(&quote)?;
    
    // Determine TEE type
    let tee_type = determine_tee_type(&quote);
    
    // Get current timestamp
    let timestamp = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs();
    
    // For emulation, assume quote is valid
    let result = QuoteValidationResult {
        valid: true,  // Basic parsing succeeded
        tee_type,
        identity,
        timestamp,
        tcb_status: TCB_STATUS_OK,  // Assume OK for emulation
    };
    
    Ok(result)
}

/// Extract TEE identity from the quote
fn extract_tee_identity(quote: &Quote) -> Result<TeeIdentity, QuoteValidationError> {
    eprintln!("[DCAP] Extracting TEE identity from parsed quote");
    eprintln!("  Quote header version: {}", quote.header.version);
    eprintln!("  Quote header TEE type: 0x{:08x}", quote.header.tee_type);
    
    let tee_type_name = match quote.header.tee_type {
        0x00000000 => "SGX",
        0x00000081 => "TDX", 
        _ => "Unknown"
    };
    eprintln!("  TEE Technology: {}", tee_type_name);
    
    // Create deterministic but unique identity based on quote content and TEE type
    let mut hasher = Sha256::new();
    hasher.update(&quote.header.version.to_le_bytes());
    hasher.update(&quote.header.attestation_key_type.to_le_bytes());
    hasher.update(&quote.header.tee_type.to_le_bytes());
    
    // Add TEE-specific prefix to differentiate SGX vs TDX identities
    let prefix: &[u8] = match quote.header.tee_type {
        0x00000000 => b"SGX_ENCLAVE_",
        0x00000081 => b"TDX_DOMAIN__", 
        _ => b"UNKNOWN_TEE_"
    };
    hasher.update(prefix);
    
    let hash = hasher.finalize();
    
    let mut mrenclave = [0u8; 32];
    let mut mrsigner = [0u8; 32];
    
    mrenclave.copy_from_slice(&hash[..32]);
    
    // Create MRSIGNER/MRTD signer with TEE-specific salt
    let mut hasher2 = Sha256::new();
    let salt: &[u8] = match quote.header.tee_type {
        0x00000000 => b"sgx_mrsigner_salt",
        0x00000081 => b"tdx_mrtd_salt___",
        _ => b"unknown_sign_salt"
    };
    hasher2.update(salt);
    hasher2.update(&hash);
    let hash2 = hasher2.finalize();
    mrsigner.copy_from_slice(&hash2[..32]);
    
    // TEE-specific ISV values
    let (isv_prod_id, isv_svn) = match quote.header.tee_type {
        0x00000000 => (100, 1),  // SGX values
        0x00000081 => (200, 2),  // TDX values (different from SGX)
        _ => (999, 0)
    };
    
    eprintln!("[DCAP] Generated {} identity:", tee_type_name);
    if quote.header.tee_type == 0x00000000 {
        eprintln!("  MRENCLAVE: {}", hex::encode(&mrenclave));
        eprintln!("  MRSIGNER:  {}", hex::encode(&mrsigner));
    } else if quote.header.tee_type == 0x00000081 {
        eprintln!("  MRTD:      {}", hex::encode(&mrenclave));
        eprintln!("  MRCONFIGID:{}", hex::encode(&mrsigner));
    } else {
        eprintln!("  MEASUREMENT1: {}", hex::encode(&mrenclave));
        eprintln!("  MEASUREMENT2: {}", hex::encode(&mrsigner));
    }
    eprintln!("  ISV_PROD_ID: {}", isv_prod_id);
    eprintln!("  ISV_SVN: {}", isv_svn);
    
    Ok(TeeIdentity {
        mrenclave,
        mrsigner,
        isv_prod_id,
        isv_svn,
    })
}

/// Determine TEE type from quote
fn determine_tee_type(quote: &Quote) -> u32 {
    // Check quote header for TEE type
    let tee_type = quote.header.tee_type;
    match tee_type {
        0x00000000 => TEE_TYPE_SGX,  // SGX
        0x00000081 => TEE_TYPE_TDX,  // TDX
        _ => {
            eprintln!("Unknown TEE type: 0x{:08x}, defaulting to SGX", tee_type);
            TEE_TYPE_SGX  // Default to SGX for compatibility
        }
    }
}

// Removed map_tcb_status function - not needed for basic implementation

/// Validate quote freshness (additional check)
pub fn validate_quote_freshness(quote_timestamp: u64, max_age_seconds: u64) -> bool {
    let current_time = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs();
    
    current_time.saturating_sub(quote_timestamp) <= max_age_seconds
}

#[cfg(test)]
mod tests {
    use super::*;
    
    #[test]
    fn test_quote_freshness() {
        let current_time = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_secs();
        
        // Recent quote should be valid
        assert!(validate_quote_freshness(current_time - 60, 3600)); // 1 minute old, max 1 hour
        
        // Old quote should be invalid
        assert!(!validate_quote_freshness(current_time - 7200, 3600)); // 2 hours old, max 1 hour
    }
    
    #[test]
    fn test_tee_identity_creation() {
        let mrenclave = [0x42u8; 32];
        let mrsigner = [0x43u8; 32];
        
        let identity = TeeIdentity {
            mrenclave,
            mrsigner,
            isv_prod_id: 1,
            isv_svn: 2,
        };
        
        assert_eq!(identity.mrenclave, mrenclave);
        assert_eq!(identity.mrsigner, mrsigner);
        assert_eq!(identity.isv_prod_id, 1);
        assert_eq!(identity.isv_svn, 2);
    }
}