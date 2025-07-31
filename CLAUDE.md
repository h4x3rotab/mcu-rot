# MCU Root-of-Trust (RoT) Key Derivation Device

## Project Overview
A tamper-proof root-of-trust key derivation device based on LPC55S6x microcontroller that provides cryptographic key derivation services for Intel TEEs (SGX/TDX) based on their attestation quotes.

## Core Requirements

### Functional Requirements
1. **Input**: Intel DCAP remote attestation quote from TEE
2. **Output**: Derived secret unique to the TEE's measurements
3. **Protocol**: Secure communication channel with mutual authentication
4. **Key Derivation**: Deterministic key derivation based on TEE measurements
5. **Zero Trust**: Device trusts no external entity after provisioning

### Security Requirements
1. **Tamper Resistance**: Physical and logical tamper protection
2. **Secure Boot**: Authenticated boot process
3. **Secure Storage**: Protected key storage using LPC55S6x PUF/PRINCE
4. **Side-Channel Protection**: Countermeasures against timing/power analysis
5. **Anti-Rollback**: Monotonic counters for version control
6. **Attestation**: Device can prove its own integrity

### Technical Stack
- **MCU**: NXP LPC55S6x (ARM Cortex-M33 with TrustZone)
- **SDK**: NXP MCUXpresso SDK
- **Crypto**: Hardware crypto accelerators (CASPER, HASHCRYPT, PRINCE)
- **Storage**: PUF-based key storage
- **Communication**: UART/SPI/I2C (TBD based on integration needs)

## Development Phases

### Phase 1: Design & Architecture ✓
- Threat model and security architecture
- Protocol design for TEE communication
- Key derivation scheme specification
- Hardware security configuration

### Phase 2: Emulation & Testing (Current)
- SDK-based implementation
- Software emulation of hardware features
- Unit tests for all components
- Security test suite
- Fuzzing and fault injection tests

### Phase 3: Hardware Implementation
- Port to real LPC55S6x hardware
- Hardware security feature enablement
- Performance optimization
- Production provisioning design

## Key Technical Decisions
- **Quote Parsing**: Need to parse Intel DCAP quotes to extract measurements
- **KDF**: Use NIST SP 800-108 KDF with hardware HMAC
- **Root Key**: Device-unique key derived from PUF
- **TEE Identity**: Based on MRENCLAVE/MRSIGNER for SGX, equivalent for TDX

## Testing Strategy
1. **Unit Tests**: All cryptographic operations
2. **Integration Tests**: Full protocol flows
3. **Security Tests**: 
   - Invalid quote rejection
   - Replay attack prevention
   - Fault injection resistance
   - Side-channel analysis
4. **Compliance Tests**: DCAP quote format compliance

## Project Structure
```
mcu-rot/
├── docs/               # Design documentation
│   ├── threat-model.md
│   ├── protocol-design.md
│   └── crypto-design.md
├── include/           # Header files
│   ├── core/         # Core types and interfaces
│   ├── crypto/       # Cryptographic operations
│   ├── protocol/     # Protocol handling
│   └── drivers/      # Hardware/emulation drivers
├── src/              # Implementation
│   ├── core/         # Main application logic
│   ├── crypto/       # Crypto implementations
│   ├── protocol/     # Protocol implementation
│   └── drivers/      # Driver implementations
├── tests/            # Test suites
├── tools/            # Build and analysis tools
└── CMakeLists.txt    # Build configuration
```

## Current Status
- ✅ Design phase completed
  - Comprehensive threat model documenting physical, firmware, protocol, cryptographic, and supply chain threats
  - Detailed protocol design with message formats and security mechanisms
  - Complete cryptographic specification following NIST standards
- ✅ Emulation implementation completed
  - Complete emulation layer for all hardware components (PUF, crypto engines, TRNG)
  - Protocol handler with message parsing and validation
  - Session management system
  - Binary protocol communication over stdin/stdout
- ✅ Testing and validation completed
  - All unit tests passing (crypto and protocol tests)
  - End-to-end protocol communication verified
  - HELLO → CHALLENGE message exchange working correctly
  - Python test client successfully communicating with emulator
- Ready for Phase 2 completion (implement remaining DCAP and crypto features)

## Completed Design Decisions
- **Authentication**: Mutual authentication using challenge-response with MCU attestation
- **Key Hierarchy**: PUF → Device Root Key → Domain Keys → TEE-specific keys
- **Quote Validation**: Full DCAP quote parsing with certificate chain verification
- **Session Security**: Ephemeral session keys with perfect forward secrecy
- **Rate Limiting**: Per-MRENCLAVE quotas with exponential backoff

## Working Emulator Features
- **Protocol Communication**: Full message parsing, validation, and response generation
- **Message Types**: HELLO, CHALLENGE, ERROR message handling implemented
- **Hardware Emulation**: PUF, TRNG, crypto engines, memory protection
- **I/O Separation**: Clean binary protocol on stdout, debug messages on stderr
- **Build System**: CMake with emulation/hardware mode switching
- **Test Suite**: Unit tests for crypto and protocol components

## Next Steps (Phase 2 Completion)
1. Implement full DCAP quote parser
   - Complete SGX quote structure parsing and validation
   - Add TDX quote support
   - Implement certificate chain validation with Intel root certificates
2. Implement production cryptographic functions
   - Replace stub HKDF with full NIST SP 800-56C implementation
   - Add real AES-GCM, HMAC, ECDSA using constant-time algorithms
   - Implement proper key derivation with measurement binding
3. Expand protocol handler
   - Add KEY_REQUEST and KEY_RESPONSE message processing
   - Implement session key establishment and management
   - Add rate limiting and anti-replay protection
4. Security hardening
   - Add comprehensive input validation and sanitization
   - Implement side-channel protections
   - Add security test suite with fault injection tests

## Build Commands
```bash
# Build in emulation mode
mkdir build && cd build
cmake .. -DEMULATION_MODE=ON
make

# Run tests
make test

# Lint
make lint

# Format code
make format
```