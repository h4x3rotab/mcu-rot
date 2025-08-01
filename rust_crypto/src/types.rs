// Standard types and error definitions

/// TEE identity structure
#[derive(Debug, Clone)]
pub struct TeeIdentity {
    pub mrenclave: [u8; 32],
    pub mrsigner: [u8; 32],
    pub isv_prod_id: u16,
    pub isv_svn: u16,
}

/// Quote validation result
#[derive(Debug, Clone)]
pub struct QuoteValidationResult {
    pub valid: bool,
    pub tee_type: u32,
    pub identity: TeeIdentity,
    pub timestamp: u64,
    pub tcb_status: u32,
}

/// TEE types
pub const TEE_TYPE_SGX: u32 = 1;
pub const TEE_TYPE_TDX: u32 = 2;

/// TCB status values
pub const TCB_STATUS_OK: u32 = 0;
pub const TCB_STATUS_OUT_OF_DATE: u32 = 1;
pub const TCB_STATUS_REVOKED: u32 = 2;
pub const TCB_STATUS_CONFIGURATION_NEEDED: u32 = 3;

/// Quote validation errors
#[derive(Debug, thiserror::Error)]
pub enum QuoteValidationError {
    #[error("Invalid quote format")]
    InvalidQuote,
    
    #[error("Quote has expired")]
    ExpiredQuote,
    
    #[error("Invalid signature")]
    InvalidSignature,
    
    #[error("TCB is out of date")]
    TcbOutOfDate,
    
    #[error("Certificate chain validation failed")]
    CertificateValidationFailed,
    
    #[error("Cryptographic operation failed")]
    CryptoError,
    
    #[error("Internal error: {0}")]
    Internal(String),
    
    #[error("Unsupported quote version")]
    UnsupportedVersion,
}

/// Crypto operation errors
#[derive(Debug, thiserror::Error)]
pub enum CryptoError {
    #[error("Invalid key length")]
    InvalidKeyLength,
    
    #[error("Invalid data length")]
    InvalidDataLength,
    
    #[error("Encryption failed")]
    EncryptionFailed,
    
    #[error("Decryption failed")]
    DecryptionFailed,
    
    #[error("MAC verification failed")]
    MacVerificationFailed,
    
    #[error("Key derivation failed")]
    KeyDerivationFailed,
}