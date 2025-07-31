# MCU-RoT TEE Communication Protocol

## Protocol Overview
The MCU-RoT device communicates with TEEs using a request-response protocol over a serial interface (UART/SPI/I2C). The protocol ensures secure key derivation with mutual authentication, freshness guarantees, and protection against replay attacks.

## Protocol Phases

### Phase 1: Handshake and Mutual Authentication
```
TEE → MCU: HELLO + Protocol Version
MCU → TEE: CHALLENGE + Nonce_MCU + MCU_Attestation
TEE → MCU: RESPONSE + Nonce_TEE + Signature
MCU → TEE: SESSION_ESTABLISHED + Session_ID
```

### Phase 2: Key Derivation Request
```
TEE → MCU: KEY_REQUEST + DCAP_Quote + Key_ID + Nonce
MCU → TEE: KEY_RESPONSE + Encrypted_Key + HMAC
```

### Phase 3: Session Termination
```
TEE → MCU: CLOSE_SESSION
MCU → TEE: SESSION_CLOSED
```

## Message Formats

### Common Header (16 bytes)
```c
typedef struct {
    uint8_t  magic[4];      // "MROT"
    uint16_t version;       // Protocol version (0x0100)
    uint16_t message_type;  // Message type identifier
    uint32_t length;        // Payload length
    uint32_t sequence_num;  // Message sequence number
} protocol_header_t;
```

### Message Types
```c
enum message_type {
    MSG_HELLO              = 0x0001,
    MSG_CHALLENGE          = 0x0002,
    MSG_RESPONSE           = 0x0003,
    MSG_SESSION_ESTABLISHED = 0x0004,
    MSG_KEY_REQUEST        = 0x0010,
    MSG_KEY_RESPONSE       = 0x0011,
    MSG_ERROR              = 0x00FF,
    MSG_CLOSE_SESSION      = 0x0020,
    MSG_SESSION_CLOSED     = 0x0021
};
```

### HELLO Message
```c
typedef struct {
    protocol_header_t header;
    uint16_t client_version;
    uint8_t  supported_features[8];
} msg_hello_t;
```

### CHALLENGE Message
```c
typedef struct {
    protocol_header_t header;
    uint8_t  nonce[32];           // Random nonce from MCU
    uint8_t  mcu_attestation[64]; // MCU attestation data
    uint8_t  signature[64];       // Signature over attestation
} msg_challenge_t;
```

### KEY_REQUEST Message
```c
typedef struct {
    protocol_header_t header;
    uint32_t quote_type;          // SGX or TDX
    uint32_t quote_length;        // Length of DCAP quote
    uint8_t  key_id[16];          // Requested key identifier
    uint8_t  nonce[32];           // Fresh nonce
    uint8_t  quote[];             // Variable-length DCAP quote
} msg_key_request_t;
```

### KEY_RESPONSE Message
```c
typedef struct {
    protocol_header_t header;
    uint8_t  encrypted_key[48];   // AES-256-GCM encrypted key + tag
    uint8_t  key_metadata[32];    // Key usage restrictions
    uint8_t  hmac[32];            // HMAC over entire response
} msg_key_response_t;
```

### ERROR Message
```c
typedef struct {
    protocol_header_t header;
    uint32_t error_code;
    uint8_t  error_details[64];
} msg_error_t;

enum error_code {
    ERR_INVALID_QUOTE      = 0x1001,
    ERR_QUOTE_EXPIRED      = 0x1002,
    ERR_INVALID_SIGNATURE  = 0x1003,
    ERR_RATE_LIMIT         = 0x1004,
    ERR_INTERNAL           = 0x1005,
    ERR_UNSUPPORTED        = 0x1006,
    ERR_INVALID_SESSION    = 0x1007,
    ERR_TAMPER_DETECTED    = 0x1008
};
```

## DCAP Quote Processing

### Intel SGX DCAP Quote Structure (Simplified)
```c
typedef struct {
    uint16_t version;
    uint16_t attestation_key_type;
    uint32_t tee_type;
    uint8_t  qe_svn[2];
    uint8_t  pce_svn[2];
    uint8_t  qe_vendor_id[16];
    uint8_t  user_data[20];
    
    // Report body
    struct {
        uint8_t  cpu_svn[16];
        uint32_t misc_select;
        uint8_t  attributes[16];
        uint8_t  mr_enclave[32];    // Measurement of enclave
        uint8_t  mr_signer[32];     // Measurement of signer
        uint16_t isv_prod_id;
        uint16_t isv_svn;
        uint8_t  report_data[64];
    } report_body;
    
    uint32_t signature_length;
    uint8_t  signature[];
} sgx_quote_t;
```

### Key Derivation Input
The MCU will derive keys based on:
1. **MRENCLAVE**: Unique measurement of the TEE code
2. **MRSIGNER**: Identity of the TEE signer
3. **ISV_PROD_ID**: Product ID assigned by ISV
4. **ISV_SVN**: Security version number
5. **KEY_ID**: Application-specific key identifier

## Security Mechanisms

### 1. Freshness and Anti-Replay
- Each session uses fresh nonces
- Sequence numbers prevent message replay
- Time-bound sessions with automatic expiry

### 2. Rate Limiting
- Maximum 10 key derivations per minute per TEE identity
- Exponential backoff on repeated failures
- Per-MRENCLAVE quotas

### 3. Quote Validation
- Verify quote signature chain up to Intel root
- Check quote freshness (< 24 hours old)
- Validate TCB status is acceptable
- Verify collateral certificates

### 4. Session Security
- Session keys derived from handshake
- All messages after handshake are authenticated
- Perfect forward secrecy using ephemeral keys

## Protocol State Machine

```
    IDLE
     |
     v
  HANDSHAKE --[error]--> ERROR --> IDLE
     |
     v
  AUTHENTICATED
     |
     v
  KEY_DERIVATION --[error]--> ERROR --> IDLE
     |
     v
  SESSION_ACTIVE
     |
     v
   CLOSED --> IDLE
```

## Implementation Notes

### Buffer Management
- Maximum message size: 64KB
- Streaming parser for large quotes
- Zero-copy where possible

### Timing Constraints
- Handshake timeout: 5 seconds
- Key derivation timeout: 10 seconds
- Session idle timeout: 60 seconds

### Error Handling
- Never leak timing information
- Generic error messages to prevent oracle attacks
- Secure wipe of sensitive data on error

## Testing Considerations

### Protocol Fuzzing
- Malformed messages
- Out-of-order messages
- Replay attacks
- Buffer overflow attempts

### Quote Validation Tests
- Valid quotes from different TEE types
- Expired quotes
- Modified quotes
- Quotes with revoked certificates

### Performance Tests
- Concurrent session handling
- Large quote processing
- Rate limiting effectiveness