#!/bin/bash
set -e

echo "=== Building MCU-RoT with Rust Crypto ==="

# Check if Rust is installed
if ! command -v cargo &> /dev/null; then
    echo "Error: Rust/Cargo not found. Please install Rust from https://rustup.rs/"
    exit 1
fi

# Build Rust crypto library first
echo "Building Rust crypto library..."
cd rust_crypto
cargo build --release
cd ..

# Check if library was built successfully
RUST_LIB="rust_crypto/target/release/libmcu_rot_crypto.a"
if [ ! -f "$RUST_LIB" ]; then
    echo "Error: Rust library not found at $RUST_LIB"
    exit 1
fi

echo "Rust library built successfully: $(ls -lh $RUST_LIB)"

# Build C project with Rust integration
echo "Building C project with Rust integration..."
mkdir -p build_rust
cd build_rust

cmake .. \
    -DEMULATION_MODE=ON \
    -DUSE_RUST_CRYPTO=ON \
    -DENABLE_TESTS=ON

make -j$(nproc)

echo "=== Build completed successfully ==="
echo "Executables:"
echo "  - Main emulator: $(pwd)/mcu_rot"
echo "  - Tests: $(pwd)/tests/"

echo ""
echo "To test the DCAP functionality:"
echo "  cd build_rust"
echo "  ./mcu_rot"
echo ""
echo "To run unit tests:"
echo "  cd build_rust"
echo "  make test"