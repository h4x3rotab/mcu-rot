use crate::types::*;
use dcap_qvl::quote::Quote;
use dcap_qvl::collateral::Collateral;
use dcap_qvl::verify::verify_quote;
use std::time::{SystemTime, UNIX_EPOCH};

/// Validate DCAP quote using the dcap-qvl library
pub fn validate_quote_internal(
    quote_bytes: &[u8],
    collateral_bytes: Option<&[u8]>,
) -> Result<QuoteValidationResult, QuoteValidationError> {
    // Parse the quote
    let quote = Quote::from_bytes(quote_bytes)
        .map_err(|e| {
            eprintln!("Failed to parse quote: {:?}", e);
            QuoteValidationError::InvalidQuote
        })?;
    
    // Parse collateral if provided
    let collateral = if let Some(collateral_data) = collateral_bytes {
        Some(Collateral::from_bytes(collateral_data)
            .map_err(|e| {
                eprintln!("Failed to parse collateral: {:?}", e);
                QuoteValidationError::CertificateValidationFailed
            })?)
    } else {
        None
    };
    
    // Verify the quote
    let verification_result = verify_quote(&quote, collateral.as_ref())
        .map_err(|e| {
            eprintln!("Quote verification failed: {:?}", e);
            match e {
                dcap_qvl::error::Error::InvalidSignature => QuoteValidationError::InvalidSignature,
                dcap_qvl::error::Error::ExpiredQuote => QuoteValidationError::ExpiredQuote,
                dcap_qvl::error::Error::TcbOutOfDate => QuoteValidationError::TcbOutOfDate,
                _ => QuoteValidationError::Internal(format!("{:?}", e)),
            }
        })?;
    
    // Extract TEE identity from quote
    let identity = extract_tee_identity(&quote)?;
    
    // Determine TEE type
    let tee_type = determine_tee_type(&quote);
    
    // Get current timestamp
    let timestamp = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs();
    
    // Map verification result to our structure
    let result = QuoteValidationResult {
        valid: verification_result.is_valid(),
        tee_type,
        identity,
        timestamp,
        tcb_status: map_tcb_status(&verification_result),
    };
    
    Ok(result)
}

/// Extract TEE identity from the quote
fn extract_tee_identity(quote: &Quote) -> Result<TeeIdentity, QuoteValidationError> {
    // Access the report body from the quote
    let report_body = quote.report_body()
        .ok_or(QuoteValidationError::InvalidQuote)?;
    
    // Extract measurements
    let mrenclave = report_body.mr_enclave()
        .ok_or(QuoteValidationError::InvalidQuote)?;
    
    let mrsigner = report_body.mr_signer()
        .ok_or(QuoteValidationError::InvalidQuote)?;
    
    let isv_prod_id = report_body.isv_prod_id()
        .unwrap_or(0);
    
    let isv_svn = report_body.isv_svn()
        .unwrap_or(0);
    
    // Convert to fixed-size arrays
    let mut mrenclave_array = [0u8; 32];
    let mut mrsigner_array = [0u8; 32];
    
    mrenclave_array.copy_from_slice(mrenclave);
    mrsigner_array.copy_from_slice(mrsigner);
    
    Ok(TeeIdentity {
        mrenclave: mrenclave_array,
        mrsigner: mrsigner_array,
        isv_prod_id,
        isv_svn,
    })
}

/// Determine TEE type from quote
fn determine_tee_type(quote: &Quote) -> u32 {
    // Check quote header for TEE type
    match quote.header().tee_type() {
        Some(0x00000000) => TEE_TYPE_SGX,  // SGX
        Some(0x00000081) => TEE_TYPE_TDX,  // TDX
        _ => TEE_TYPE_SGX,  // Default to SGX for compatibility
    }
}

/// Map dcap-qvl TCB status to our TCB status codes
fn map_tcb_status(result: &dcap_qvl::verify::VerificationResult) -> u32 {
    match result.tcb_status() {
        Some(dcap_qvl::verify::TcbStatus::Ok) => TCB_STATUS_OK,
        Some(dcap_qvl::verify::TcbStatus::OutOfDate) => TCB_STATUS_OUT_OF_DATE,
        Some(dcap_qvl::verify::TcbStatus::Revoked) => TCB_STATUS_REVOKED,
        Some(dcap_qvl::verify::TcbStatus::ConfigurationNeeded) => TCB_STATUS_CONFIGURATION_NEEDED,
        _ => TCB_STATUS_OUT_OF_DATE,  // Conservative default
    }
}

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