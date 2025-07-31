# MCU-RoT Threat Model and Security Architecture

## System Overview
The MCU-RoT device provides cryptographic key derivation services to Intel TEEs (SGX/TDX) based on their attestation quotes. The device operates in a zero-trust model where it only trusts its own integrity and the cryptographic guarantees provided by Intel's attestation infrastructure.

## Assets to Protect
1. **Device Root Key (DRK)**: Master key derived from PUF, never leaves secure storage
2. **Derived Keys**: Keys generated for specific TEEs based on their measurements
3. **Device Firmware**: Integrity and authenticity of the RoT firmware
4. **Attestation State**: Anti-rollback counters and device attestation keys
5. **Protocol State**: Session keys and anti-replay mechanisms

## Threat Actors
1. **Remote Attackers**: Network-based attacks on communication protocol
2. **Malicious TEEs**: Compromised or malicious TEE applications
3. **Physical Attackers**: Direct physical access to the device
4. **Supply Chain Attackers**: Compromise during manufacturing/provisioning
5. **Side-Channel Attackers**: Power/timing/EM analysis capabilities

## Threat Categories

### T1: Physical Attacks
- **T1.1**: Physical tampering to extract keys
  - *Mitigation*: LPC55S6x tamper detection, PUF-based keys, secure key deletion
- **T1.2**: Fault injection (voltage/clock glitching)
  - *Mitigation*: Dual-rail logic, error detection, secure fail state
- **T1.3**: Side-channel analysis (DPA/SPA/EM)
  - *Mitigation*: Hardware crypto engines, randomization, masking

### T2: Firmware Attacks
- **T2.1**: Firmware modification/replacement
  - *Mitigation*: Secure boot with ROM-based root of trust
- **T2.2**: Firmware rollback attacks
  - *Mitigation*: Monotonic counters, version binding
- **T2.3**: Debug interface attacks
  - *Mitigation*: Debug port disabled in production

### T3: Protocol Attacks
- **T3.1**: Quote replay attacks
  - *Mitigation*: Nonce-based freshness, timestamp verification
- **T3.2**: Man-in-the-middle attacks
  - *Mitigation*: Mutual authentication, encrypted channel
- **T3.3**: Denial of service
  - *Mitigation*: Rate limiting, resource quotas

### T4: Cryptographic Attacks
- **T4.1**: Weak random number generation
  - *Mitigation*: Hardware TRNG with health checks
- **T4.2**: Key derivation weaknesses
  - *Mitigation*: NIST-approved KDF, proper key separation
- **T4.3**: Quote forgery
  - *Mitigation*: Intel root certificate validation

### T5: Supply Chain Attacks
- **T5.1**: Malicious provisioning
  - *Mitigation*: Secure provisioning protocol, attestation
- **T5.2**: Hardware trojans
  - *Mitigation*: Trusted foundry, hardware validation

## Security Architecture

### Hardware Security Features
1. **ARM TrustZone-M**: Isolation between secure and non-secure worlds
2. **PUF (Physical Unclonable Function)**: Device-unique key generation
3. **PRINCE Encryption**: On-the-fly memory encryption
4. **Secure Boot ROM**: Immutable root of trust
5. **Tamper Detection**: Active mesh, temperature/voltage monitoring
6. **Hardware Crypto**: CASPER (RSA/ECC), HASHCRYPT (SHA/AES)

### Software Security Architecture

```
+------------------+
|   Secure World   |
+------------------+
| Key Derivation   |
| Quote Validation |
| Crypto Services  |
+------------------+
|  Secure Storage  |
|  (PUF/PRINCE)    |
+------------------+

+------------------+
| Non-Secure World |
+------------------+
| Protocol Handler |
| Message Queue    |
| Rate Limiting    |
+------------------+
| Comm Interface   |
| (UART/SPI/I2C)   |
+------------------+
```

### Key Hierarchy

```
PUF → Device Root Key (DRK)
         ↓
    KDF_1(DRK, "ATTESTATION") → Device Attestation Key
         ↓
    KDF_2(DRK, "DERIVATION") → Key Derivation Master Key (KDMK)
         ↓
    KDF_3(KDMK, TEE_Measurements) → TEE-Specific Key
```

### Security Boundaries
1. **Physical Boundary**: Tamper-resistant enclosure
2. **TrustZone Boundary**: Secure/Non-secure world isolation
3. **Cryptographic Boundary**: Key material never in plaintext outside secure world
4. **Protocol Boundary**: Authenticated and encrypted communication

## Security Requirements

### Boot Security
- Secure boot from ROM with certificate chain validation
- Anti-rollback protection using monotonic counters
- Measured boot with attestation capability

### Runtime Security
- Constant-time cryptographic operations
- Stack protection and buffer overflow detection
- Secure exception handling
- Memory protection unit (MPU) configuration

### Key Management
- Keys derived deterministically from PUF
- No persistent storage of sensitive keys
- Secure key deletion on tamper detection
- Key usage restrictions enforced by hardware

### Communication Security
- Mutual authentication before key derivation
- Fresh nonce for each session
- Encrypted communication channel
- Quote validation before processing

## Compliance Considerations
- FIPS 140-3 Level 3 physical security requirements
- Common Criteria EAL4+ considerations
- Intel DCAP specification compliance
- NIST cryptographic algorithm validation