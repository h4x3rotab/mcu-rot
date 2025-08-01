#!/usr/bin/env python3
"""
Real DCAP Quote Validation Demo

This script uses a real Intel SGX quote and collateral for testing.
"""

import struct
import subprocess
import tempfile
import os

def load_real_sgx_quote():
    """Load the real SGX quote from file"""
    with open('tools/real_sgx_quote.bin', 'rb') as f:
        return f.read()

def load_sgx_collateral():
    """Load the SGX quote collateral JSON"""
    with open('tools/sgx_quote_collateral.json', 'rb') as f:
        return f.read()

def create_key_request_message(quote, collateral):
    """Create a KEY_REQUEST message containing the real quote and collateral"""
    
    # Protocol header
    magic = b"MROT"
    version = 0x0100  # Version 1.0
    msg_type = 0x0010  # MSG_TYPE_KEY_REQUEST
    sequence = 1
    
    # Key request payload
    quote_type = 1  # TEE_TYPE_SGX
    quote_length = len(quote)
    collateral_length = len(collateral) if collateral else 0
    key_id = b'real_sgx_key_001'  # 16 bytes
    nonce = b'\x11' * 32  # 32 bytes nonce
    
    # Calculate total payload length
    payload_length = 4 + 4 + 4 + 16 + 32 + quote_length + collateral_length  # quote_type + quote_length + collateral_length + key_id + nonce + quote + collateral
    
    header = struct.pack('<4sHHII', magic, version, msg_type, payload_length, sequence)
    payload = struct.pack('<III16s32s', quote_type, quote_length, collateral_length, key_id, nonce) + quote
    
    if collateral:
        payload += collateral
    
    return header + payload

def analyze_quote(quote):
    """Analyze the real quote structure"""
    print(f"Real SGX quote analysis:")
    print(f"  - Total size: {len(quote)} bytes")
    
    if len(quote) >= 48:
        # Parse basic header
        version = struct.unpack('<H', quote[0:2])[0]
        sign_type = struct.unpack('<H', quote[2:4])[0]
        print(f"  - Quote version: {version}")
        print(f"  - Signature type: {sign_type}")
    
    # The report body starts at a fixed offset in SGX quotes
    # For real quotes, this contains the actual enclave measurements
    if len(quote) >= 384:
        # SGX Report structure has MRENCLAVE at offset 112 and MRSIGNER at offset 176
        # But we need to account for the quote header first
        report_offset = 48  # Typical quote header size
        if len(quote) >= report_offset + 384:
            mrenclave_offset = report_offset + 64
            mrsigner_offset = report_offset + 128
            
            if len(quote) >= mrsigner_offset + 32:
                mrenclave = quote[mrenclave_offset:mrenclave_offset + 32]
                mrsigner = quote[mrsigner_offset:mrsigner_offset + 32]
                print(f"  - MRENCLAVE: {mrenclave.hex()}")
                print(f"  - MRSIGNER:  {mrsigner.hex()}")

def test_real_dcap_with_emulator():
    """Test real DCAP quote validation with the MCU-RoT emulator"""
    
    print("=== Real DCAP Quote Validation Demo ===")
    
    # Load real SGX quote and collateral
    quote = load_real_sgx_quote()
    collateral = load_sgx_collateral()
    
    print(f"Loaded real SGX quote ({len(quote)} bytes)")
    print(f"Loaded collateral data ({len(collateral)} bytes)")
    
    # Analyze the quote
    analyze_quote(quote)
    
    # Create KEY_REQUEST message with collateral
    message = create_key_request_message(quote, collateral)
    print(f"\nCreated KEY_REQUEST message with collateral ({len(message)} bytes)")
    print(f"  - Quote: {len(quote)} bytes")
    print(f"  - Collateral: {len(collateral)} bytes")
    
    # Write message to temporary file
    with tempfile.NamedTemporaryFile(mode='wb', delete=False) as f:
        f.write(message)
        input_file = f.name
    
    try:
        print(f"\nTesting with MCU-RoT emulator (Rust DCAP validation)...")
        
        # Test with Rust crypto emulator
        if os.path.exists('build_rust/mcu_rot'):
            print("\n--- Testing with Real SGX Quote ---")
            result = subprocess.run(['./mcu_rot'], 
                                  stdin=open(input_file, 'rb'),
                                  stdout=subprocess.PIPE, 
                                  stderr=subprocess.PIPE,
                                  timeout=10,
                                  cwd='build_rust')
            
            print("STDERR (debug output):")
            stderr_output = result.stderr.decode('utf-8', errors='ignore')
            print(stderr_output)
            
            if result.stdout:
                print(f"STDOUT: {len(result.stdout)} bytes of binary response")
                # Try to parse response header
                if len(result.stdout) >= 16:
                    magic = result.stdout[0:4]
                    version = struct.unpack('<H', result.stdout[4:6])[0]
                    msg_type = struct.unpack('<H', result.stdout[6:8])[0]
                    length = struct.unpack('<I', result.stdout[8:12])[0]
                    sequence = struct.unpack('<I', result.stdout[12:16])[0]
                    
                    print(f"Response header:")
                    print(f"  - Magic: {magic}")
                    print(f"  - Version: 0x{version:04x}")
                    print(f"  - Message Type: 0x{msg_type:04x}")
                    print(f"  - Length: {length}")
                    print(f"  - Sequence: {sequence}")
                    
                    # Check if it's a KEY_RESPONSE (0x0011) or ERROR (0x00FF)
                    if msg_type == 0x0011:
                        print("✅ Received KEY_RESPONSE - Quote validation successful!")
                        if len(result.stdout) >= 16 + 48:
                            derived_key = result.stdout[16:16+32]
                            print(f"  - Derived key (first 32 bytes): {derived_key.hex()}")
                    elif msg_type == 0x00FF:
                        print("❌ Received ERROR response")
                        if len(result.stdout) > 20:
                            error_code = struct.unpack('<I', result.stdout[16:20])[0]
                            print(f"  - Error code: 0x{error_code:04x}")
                    else:
                        print(f"? Unknown response type: 0x{msg_type:04x}")
                        
        else:
            print("❌ Rust build not found. Run './build_with_rust.sh' first")
            
    except subprocess.TimeoutExpired:
        print("⏱️  Process timed out")
    except FileNotFoundError:
        print("❌ mcu_rot executable not found. Please build the project first.")
    except Exception as e:
        print(f"❌ Error: {e}")
    finally:
        # Clean up
        try:
            os.unlink(input_file)
        except:
            pass

if __name__ == "__main__":
    test_real_dcap_with_emulator()