# MCU Root-of-Trust (RoT) Key Derivation Device

A secure, tamper-proof root-of-trust device for Intel TEE (SGX/TDX) key derivation based on NXP LPC55S6x microcontroller.

## Overview

This device provides cryptographic key derivation services to Intel TEEs based on their remote attestation quotes. It operates in a zero-trust model, deriving unique keys for each TEE based on its measurements.

## Features

- **Hardware Security**: Leverages LPC55S6x security features (TrustZone-M, PUF, secure boot)
- **Intel DCAP Support**: Validates SGX and TDX attestation quotes
- **Deterministic Key Derivation**: Same TEE always gets the same key
- **Tamper Protection**: Physical and logical tamper resistance
- **Zero Trust**: Device trusts only its own integrity

## Architecture

See documentation in the `docs/` directory:
- [Threat Model](docs/threat-model.md)
- [Protocol Design](docs/protocol-design.md)
- [Cryptographic Design](docs/crypto-design.md)

## Building

### Prerequisites

- CMake 3.20+
- ARM GCC toolchain (for hardware builds)
- NXP MCUXpresso SDK (for hardware builds)
- Standard C development tools (for emulation)

### Emulation Build

```bash
mkdir build
cd build
cmake .. -DEMULATION_MODE=ON
make
```

### Hardware Build

```bash
mkdir build
cd build
cmake .. -DEMULATION_MODE=OFF -DSDK_PATH=/path/to/SDK
make
```

### Running Tests

```bash
cd build
make test
```

## Development Status

Currently in Phase 1 (Design) and beginning Phase 2 (Emulation).

- [x] Threat model and security architecture
- [x] Protocol design
- [x] Cryptographic specification
- [x] Basic project structure
- [ ] DCAP quote parser implementation
- [ ] Key derivation implementation
- [ ] Protocol handler implementation
- [ ] Test suite
- [ ] Hardware integration

## Security Considerations

This is a security-critical device. All contributions must:
- Follow secure coding practices
- Include appropriate tests
- Be reviewed for security implications
- Maintain constant-time operations for crypto

## License

TBD