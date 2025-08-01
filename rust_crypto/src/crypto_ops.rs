use crate::types::*;
use hkdf::Hkdf;
use sha2::Sha256;
use aes_gcm::{Aes256Gcm, KeyInit, AeadInPlace, Nonce};
use aes_gcm::aead::{Key, Tag};
use ring::hmac;

/// Derive TEE-specific key using HKDF-SHA256
pub fn derive_tee_key_internal(
    master_key: &[u8],
    identity: &TeeIdentity,
    key_id: &[u8],
    nonce: &[u8],
    output: &mut [u8],
) -> Result<(), CryptoError> {
    if master_key.len() != 32 || output.len() != 32 {
        return Err(CryptoError::InvalidKeyLength);
    }
    
    // Prepare info parameter by concatenating identity fields
    let mut info = Vec::with_capacity(32 + 32 + 2 + 2 + key_id.len());
    info.extend_from_slice(&identity.mrenclave);
    info.extend_from_slice(&identity.mrsigner);
    info.extend_from_slice(&identity.isv_prod_id.to_le_bytes());
    info.extend_from_slice(&identity.isv_svn.to_le_bytes());
    info.extend_from_slice(key_id);
    
    // Use HKDF to derive the key
    let hk = Hkdf::<Sha256>::new(Some(nonce), master_key);
    
    hk.expand(&info, output)
        .map_err(|_| CryptoError::KeyDerivationFailed)?;
    
    Ok(())
}

/// Compute HMAC-SHA256
pub fn compute_hmac_sha256(
    key: &[u8],
    data: &[u8],
    output: &mut [u8],
) -> Result<(), CryptoError> {
    if output.len() < 32 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    // Use ring for HMAC-SHA256
    let key = hmac::Key::new(hmac::HMAC_SHA256, key);
    let tag = hmac::sign(&key, data);
    
    output[..32].copy_from_slice(tag.as_ref());
    
    Ok(())
}

/// Verify HMAC-SHA256
pub fn verify_hmac_sha256(
    key: &[u8],
    data: &[u8],
    expected_mac: &[u8],
) -> Result<(), CryptoError> {
    if expected_mac.len() != 32 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    let key = hmac::Key::new(hmac::HMAC_SHA256, key);
    
    hmac::verify(&key, data, expected_mac)
        .map_err(|_| CryptoError::MacVerificationFailed)?;
    
    Ok(())
}

/// AES-256-GCM encryption
pub fn aes_gcm_encrypt_internal(
    key: &[u8],
    iv: &[u8],
    aad: &[u8],
    plaintext: &[u8],
    ciphertext: &mut [u8],
    tag: &mut [u8],
) -> Result<(), CryptoError> {
    if key.len() != 32 {
        return Err(CryptoError::InvalidKeyLength);
    }
    
    if iv.len() != 12 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    if tag.len() != 16 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    if ciphertext.len() != plaintext.len() {
        return Err(CryptoError::InvalidDataLength);
    }
    
    // Create AES-GCM cipher
    let key = Key::<Aes256Gcm>::from_slice(key);
    let cipher = Aes256Gcm::new(key);
    let nonce = Nonce::from_slice(iv);
    
    // Prepare data with AAD for encryption
    let mut buffer = Vec::with_capacity(plaintext.len() + 16);
    buffer.extend_from_slice(plaintext);
    
    // Encrypt in place
    let tag_bytes = cipher
        .encrypt_in_place_detached(nonce, aad, &mut buffer)
        .map_err(|_| CryptoError::EncryptionFailed)?;
    
    ciphertext.copy_from_slice(&buffer);
    tag.copy_from_slice(tag_bytes.as_slice());
    
    Ok(())
}

/// AES-256-GCM decryption
pub fn aes_gcm_decrypt_internal(
    key: &[u8],
    iv: &[u8],
    aad: &[u8],
    ciphertext: &[u8],
    tag: &[u8],
    plaintext: &mut [u8],
) -> Result<(), CryptoError> {
    if key.len() != 32 {
        return Err(CryptoError::InvalidKeyLength);
    }
    
    if iv.len() != 12 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    if tag.len() != 16 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    if plaintext.len() != ciphertext.len() {
        return Err(CryptoError::InvalidDataLength);
    }
    
    // Create AES-GCM cipher
    let key = Key::<Aes256Gcm>::from_slice(key);
    let cipher = Aes256Gcm::new(key);
    let nonce = Nonce::from_slice(iv);
    
    // We don't need to combine - decrypt_in_place_detached handles separately
    
    // Prepare buffer for decryption
    let mut buffer = Vec::from(ciphertext);
    let tag_slice = Tag::<Aes256Gcm>::from_slice(tag);
    
    // Decrypt in place
    cipher
        .decrypt_in_place_detached(nonce, aad, &mut buffer, tag_slice)
        .map_err(|_| CryptoError::DecryptionFailed)?;
    
    plaintext.copy_from_slice(&buffer);
    
    Ok(())
}

/// Compute SHA256 hash
pub fn compute_sha256(data: &[u8], output: &mut [u8]) -> Result<(), CryptoError> {
    use sha2::{Digest, Sha256};
    
    if output.len() < 32 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    let mut hasher = Sha256::new();
    hasher.update(data);
    let result = hasher.finalize();
    
    output[..32].copy_from_slice(&result);
    
    Ok(())
}

/// Get device root key (emulated PUF-derived key)
pub fn get_device_root_key_internal(output: &mut [u8]) -> Result<(), CryptoError> {
    use sha2::{Digest, Sha256};
    
    if output.len() < 32 {
        return Err(CryptoError::InvalidDataLength);
    }
    
    // In emulation mode, derive a deterministic key from system info
    // In real hardware, this would use PUF (Physical Unclonable Function)
    let device_info = b"MCU_ROT_DEVICE_EMULATION_SEED_v1.0";
    let mut hasher = Sha256::new();
    hasher.update(device_info);
    
    // Add some entropy based on compile-time info for uniqueness
    #[cfg(debug_assertions)]
    hasher.update(b"_DEBUG_BUILD");
    #[cfg(not(debug_assertions))]
    hasher.update(b"_RELEASE_BUILD");
    
    let result = hasher.finalize();
    output[..32].copy_from_slice(&result);
    
    eprintln!("[CRYPTO] Generated device root key (emulated PUF)");
    
    Ok(())
}

/// Generate cryptographically secure random bytes
pub fn generate_random_bytes(output: &mut [u8]) -> Result<(), CryptoError> {
    use ring::rand::{SystemRandom, SecureRandom};
    
    let rng = SystemRandom::new();
    rng.fill(output)
        .map_err(|_| CryptoError::KeyDerivationFailed)?;
    
    Ok(())
}

/// Constant-time comparison
pub fn constant_time_compare(a: &[u8], b: &[u8]) -> bool {
    use ring::constant_time;
    
    if a.len() != b.len() {
        return false;
    }
    
    constant_time::verify_slices_are_equal(a, b).is_ok()
}

#[cfg(test)]
mod tests {
    use super::*;
    
    #[test]
    fn test_hkdf_derivation() {
        let master_key = [0x42u8; 32];
        let identity = TeeIdentity {
            mrenclave: [0x01u8; 32],
            mrsigner: [0x02u8; 32],
            isv_prod_id: 1,
            isv_svn: 2,
        };
        let key_id = b"test_key";
        let nonce = [0x03u8; 32];
        let mut output = [0u8; 32];
        
        assert!(derive_tee_key_internal(&master_key, &identity, key_id, &nonce, &mut output).is_ok());
        
        // Derived key should not be all zeros or same as input
        assert_ne!(output, [0u8; 32]);
        assert_ne!(output, master_key);
    }
    
    #[test]
    fn test_hmac_operations() {
        let key = b"test_key";
        let data = b"test_data";
        let mut mac = [0u8; 32];
        
        // Compute HMAC
        assert!(compute_hmac_sha256(key, data, &mut mac).is_ok());
        
        // Verify HMAC
        assert!(verify_hmac_sha256(key, data, &mac).is_ok());
        
        // Verification should fail with wrong MAC
        let mut wrong_mac = mac;
        wrong_mac[0] ^= 1;
        assert!(verify_hmac_sha256(key, data, &wrong_mac).is_err());
    }
    
    #[test]
    fn test_aes_gcm_roundtrip() {
        let key = [0x42u8; 32];
        let iv = [0x43u8; 12];
        let aad = b"additional_data";
        let plaintext = b"Hello, World!";
        
        let mut ciphertext = vec![0u8; plaintext.len()];
        let mut tag = [0u8; 16];
        let mut decrypted = vec![0u8; plaintext.len()];
        
        // Encrypt
        assert!(aes_gcm_encrypt_internal(
            &key, &iv, aad, plaintext, &mut ciphertext, &mut tag
        ).is_ok());
        
        // Decrypt
        assert!(aes_gcm_decrypt_internal(
            &key, &iv, aad, &ciphertext, &tag, &mut decrypted
        ).is_ok());
        
        // Should get back original plaintext
        assert_eq!(decrypted, plaintext);
    }
    
    #[test]
    fn test_constant_time_compare() {
        let a = b"hello";
        let b = b"hello";
        let c = b"world";
        
        assert!(constant_time_compare(a, b));
        assert!(!constant_time_compare(a, c));
        assert!(!constant_time_compare(a, b"hell")); // Different lengths
    }
}