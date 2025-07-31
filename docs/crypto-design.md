# MCU-RoT Cryptographic Design

## Overview
This document specifies the cryptographic operations and key derivation schemes used by the MCU-RoT device. All cryptographic operations follow NIST standards and leverage the LPC55S6x hardware acceleration where possible.

## Key Hierarchy and Derivation

### Root Key Generation
```
Physical Unclonable Function (PUF)
    ↓
Device-Unique Root Key (DRK) - 256 bits
    ├─→ Device Attestation Key (DAK)
    ├─→ Key Derivation Master Key (KDMK)
    └─→ Storage Encryption Key (SEK)
```

### Key Derivation Functions

#### 1. Device Root Key (DRK) from PUF
```
DRK = PUF_Enroll() || Error_Correction_Code
// Reconstructed on each boot, never stored
```

#### 2. Domain-Specific Keys from DRK
Using NIST SP 800-108 KDF in Counter Mode:
```
Domain_Key = KDF(DRK, Label, Context, L)

Where:
- KDF: HMAC-SHA256-based KDF
- Label: Domain identifier (e.g., "ATTESTATION", "DERIVATION", "STORAGE")
- Context: Additional binding data
- L: Output length in bits
```

#### 3. TEE-Specific Key Derivation
```
TEE_Key = HKDF-SHA256(
    IKM = KDMK,
    salt = Nonce || Session_ID,
    info = MRENCLAVE || MRSIGNER || ISV_PROD_ID || ISV_SVN || KEY_ID,
    L = 256 bits
)
```

### Detailed KDF Specification

#### HKDF (NIST SP 800-56C Rev. 2)
```c
// HKDF-Extract
PRK = HMAC-SHA256(salt, IKM)

// HKDF-Expand
T(0) = empty
T(1) = HMAC-SHA256(PRK, T(0) || info || 0x01)
T(2) = HMAC-SHA256(PRK, T(1) || info || 0x02)
...
OKM = T(1) || T(2) || ... || T(N)
```

#### Key Derivation Parameters
```c
typedef struct {
    uint8_t mrenclave[32];    // TEE measurement
    uint8_t mrsigner[32];     // Signer identity
    uint16_t isv_prod_id;     // Product ID
    uint16_t isv_svn;         // Security version
    uint8_t key_id[16];       // Application key ID
    uint8_t nonce[32];        // Fresh randomness
} kdf_input_t;
```

## Cryptographic Primitives

### Hash Functions
- **Primary**: SHA-256 (HASHCRYPT accelerated)
- **Extended**: SHA-384/512 for special cases
- **Usage**: Quote validation, KDF, HMAC

### Symmetric Encryption
- **Algorithm**: AES-256-GCM
- **Implementation**: Hardware AES engine
- **Key Size**: 256 bits
- **IV/Nonce**: 96 bits (unique per message)
- **Tag Size**: 128 bits

### Message Authentication
- **Algorithm**: HMAC-SHA256
- **Key Size**: 256 bits
- **Output**: 256 bits (may truncate to 128)

### Digital Signatures (for attestation)
- **Algorithm**: ECDSA with P-256
- **Implementation**: CASPER ECC engine
- **Hash**: SHA-256
- **Key Generation**: Deterministic from DAK

### Random Number Generation
- **TRNG**: Hardware true RNG with health monitoring
- **DRBG**: CTR_DRBG (NIST SP 800-90A)
- **Entropy**: Minimum 256 bits for key generation

## Cryptographic Operations

### 1. Quote Validation
```python
def validate_quote(quote, collateral):
    # 1. Parse quote structure
    header, report_body, signature = parse_quote(quote)
    
    # 2. Verify signature chain
    verify_certificate_chain(collateral.cert_chain)
    
    # 3. Verify quote signature
    public_key = extract_public_key(collateral.qe_cert)
    verify_ecdsa(report_body, signature, public_key)
    
    # 4. Check freshness
    if current_time() - quote.timestamp > MAX_QUOTE_AGE:
        return QUOTE_EXPIRED
    
    # 5. Validate TCB status
    if not is_tcb_acceptable(quote.tcb_info):
        return TCB_OUT_OF_DATE
    
    return VALID
```

### 2. Key Derivation Protocol
```python
def derive_tee_key(quote, key_id, nonce):
    # 1. Extract TEE identity
    tee_identity = extract_identity(quote)
    
    # 2. Prepare KDF input
    kdf_input = serialize(
        tee_identity.mrenclave,
        tee_identity.mrsigner,
        tee_identity.isv_prod_id,
        tee_identity.isv_svn,
        key_id,
        nonce
    )
    
    # 3. Derive key using HKDF
    salt = generate_salt(nonce, session_id)
    tee_key = hkdf_sha256(
        ikm=KDMK,
        salt=salt,
        info=kdf_input,
        length=32
    )
    
    # 4. Apply key wrapping for transport
    wrapped_key = aes_key_wrap(tee_key, session_key)
    
    return wrapped_key
```

### 3. Session Key Establishment
```python
def establish_session(client_nonce, server_nonce):
    # Generate ephemeral ECDH key pair
    server_private, server_public = generate_ecdh_keypair()
    
    # Compute shared secret
    shared_secret = ecdh(server_private, client_public)
    
    # Derive session keys
    session_keys = hkdf_sha256(
        ikm=shared_secret,
        salt=client_nonce || server_nonce,
        info="MCU_ROT_SESSION_V1",
        length=64
    )
    
    encryption_key = session_keys[0:32]
    mac_key = session_keys[32:64]
    
    return encryption_key, mac_key
```

## Security Properties

### Key Separation
- Different keys for different purposes (attestation, derivation, storage)
- Domain separation using KDF labels
- Version binding in key derivation

### Forward Secrecy
- Session keys are ephemeral
- Old session keys cannot decrypt new sessions
- TEE keys bound to security version

### Key Commitment
- Keys cryptographically bound to TEE identity
- Cannot derive same key for different TEE
- Includes all security-relevant measurements

### Side-Channel Resistance
- Hardware crypto engines with DPA countermeasures
- Constant-time implementations
- Random delays and dummy operations

## Implementation Guidelines

### Hardware Acceleration Usage
```c
// SHA-256 using HASHCRYPT
hashcrypt_handle_t handle;
HASHCRYPT_SHA256_Init(&handle);
HASHCRYPT_SHA256_Update(&handle, data, length);
HASHCRYPT_SHA256_Finish(&handle, hash);

// AES-GCM using CASPER
casper_handle_t casper;
CASPER_AES256_GCM_Encrypt(&casper, plaintext, ciphertext, 
                          aad, iv, tag);

// TRNG for nonce generation
TRNG_GetRandomData(TRNG0, nonce, sizeof(nonce));
```

### Secure Coding Practices
1. Always check return values from crypto operations
2. Clear sensitive data after use
3. Use volatile pointers for key material
4. Implement fault detection for critical operations
5. Verify computations with redundancy

### Testing Requirements
1. Known Answer Tests (KAT) for all algorithms
2. Statistical tests for RNG output
3. Negative testing with invalid inputs
4. Timing analysis to verify constant-time
5. Fault injection testing

## Compliance and Standards
- FIPS 140-3: Approved algorithms only
- NIST SP 800-90A: Random number generation
- NIST SP 800-108: Key derivation
- NIST SP 800-56C: HKDF specification
- NIST SP 800-38D: AES-GCM mode
- Intel DCAP: Quote format and validation