#!/usr/bin/env python3
"""
TDX DCAP Quote Validation Demo

This script uses a real Intel TDX quote and collateral for testing.
TDX (Trust Domain Extensions) is Intel's newer TEE technology.
"""

import struct
import subprocess
import tempfile
import os

def load_real_tdx_quote():
    """Load the real TDX quote from file"""
    with open('tools/real_tdx_quote.bin', 'rb') as f:
        return f.read()

def load_tdx_collateral():
    """Load the TDX quote collateral JSON"""
    with open('tools/tdx_quote_collateral.json', 'rb') as f:
        return f.read()

def create_key_request_message(quote, collateral):
    """Create a KEY_REQUEST message containing the real TDX quote and collateral"""
    
    # Protocol header
    magic = b"MROT"
    version = 0x0100  # Version 1.0
    msg_type = 0x0010  # MSG_TYPE_KEY_REQUEST
    sequence = 1
    
    # Key request payload
    quote_type = 2  # TEE_TYPE_TDX (different from SGX which is 1)
    quote_length = len(quote)
    collateral_length = len(collateral) if collateral else 0
    key_id = b'real_tdx_key_001'  # 16 bytes
    nonce = b'\x22' * 32  # 32 bytes nonce (different from SGX)
    
    # Calculate total payload length
    payload_length = 4 + 4 + 4 + 16 + 32 + quote_length + collateral_length  # quote_type + quote_length + collateral_length + key_id + nonce + quote + collateral
    
    header = struct.pack('<4sHHII', magic, version, msg_type, payload_length, sequence)
    payload = struct.pack('<III16s32s', quote_type, quote_length, collateral_length, key_id, nonce) + quote
    
    if collateral:
        payload += collateral
    
    return header + payload

def analyze_tdx_quote(quote):
    """Analyze the real TDX quote structure"""
    print(f"Real TDX quote analysis:")
    print(f"  - Total size: {len(quote)} bytes")
    
    if len(quote) >= 48:
        # Parse basic header
        version = struct.unpack('<H', quote[0:2])[0]
        sign_type = struct.unpack('<H', quote[2:4])[0]
        tee_type = struct.unpack('<I', quote[4:8])[0]
        print(f"  - Quote version: {version}")
        print(f"  - Signature type: {sign_type}")
        print(f"  - TEE type: 0x{tee_type:08x} {'(TDX)' if tee_type == 0x00000081 else '(Unknown)'}")
    
    # TDX quotes have a different structure than SGX
    # The TD Report is at a different offset and has different measurements
    if len(quote) >= 584:  # TDX reports are typically larger
        # TDX Report structure has different offsets than SGX
        # MRTD (TDX equivalent of MRENCLAVE) and MRCONFIGID are at different locations
        print(f"  - Contains TDX TD Report structure")
        
        # For demonstration, let's try to extract some basic info
        # Note: TDX report structure is different from SGX
        # This is a simplified extraction for demo purposes
        if len(quote) >= 112:
            # Try to extract some measurement-like data from the quote
            measurement1 = quote[64:96] if len(quote) >= 96 else quote[48:80]
            measurement2 = quote[96:128] if len(quote) >= 128 else quote[80:112]
            print(f"  - Sample measurement 1: {measurement1.hex()}")
            print(f"  - Sample measurement 2: {measurement2.hex()}")

def test_tdx_dcap_with_emulator():
    """Test real TDX DCAP quote validation with the MCU-RoT emulator"""
    
    print("=== TDX DCAP Quote Validation Demo ===")
    
    # Load real TDX quote and collateral
    quote = load_real_tdx_quote()
    collateral = load_tdx_collateral()
    
    print(f"Loaded real TDX quote ({len(quote)} bytes)")
    print(f"Loaded TDX collateral data ({len(collateral)} bytes)")
    
    # Analyze the quote
    analyze_tdx_quote(quote)
    
    # Create KEY_REQUEST message with collateral
    message = create_key_request_message(quote, collateral)
    print(f"\nCreated TDX KEY_REQUEST message with collateral ({len(message)} bytes)")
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
            print("\n--- Testing with Real TDX Quote ---")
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
                        print("✅ Received TDX KEY_RESPONSE - Quote validation successful!")
                        if len(result.stdout) >= 16 + 48:
                            derived_key = result.stdout[16:16+32]
                            print(f"  - TDX Derived key (first 32 bytes): {derived_key.hex()}")
                            
                            # Compare with SGX key to show they're different
                            print(f"  - Note: TDX keys should be different from SGX keys due to different TEE type")
                    elif msg_type == 0x00FF:
                        print("❌ Received ERROR response")
                        if len(result.stdout) > 20:
                            error_code = struct.unpack('<I', result.stdout[16:20])[0]
                            print(f"  - Error code: 0x{error_code:04x}")
                            if len(result.stdout) > 24:
                                error_msg = result.stdout[20:].decode('utf-8', errors='ignore').strip('\x00')
                                print(f"  - Error message: {error_msg}")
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

def compare_sgx_and_tdx():
    """Compare SGX and TDX quotes side by side"""
    print("\n=== SGX vs TDX Comparison ===")
    
    if os.path.exists('tools/real_sgx_quote.bin') and os.path.exists('tools/real_tdx_quote.bin'):
        with open('tools/real_sgx_quote.bin', 'rb') as f:
            sgx_quote = f.read()
        with open('tools/real_tdx_quote.bin', 'rb') as f:
            tdx_quote = f.read()
            
        print(f"SGX Quote: {len(sgx_quote)} bytes")
        print(f"TDX Quote: {len(tdx_quote)} bytes")
        
        # Compare headers
        if len(sgx_quote) >= 8 and len(tdx_quote) >= 8:
            sgx_tee_type = struct.unpack('<I', sgx_quote[4:8])[0]
            tdx_tee_type = struct.unpack('<I', tdx_quote[4:8])[0]
            print(f"SGX TEE Type: 0x{sgx_tee_type:08x}")
            print(f"TDX TEE Type: 0x{tdx_tee_type:08x}")
        
        print("Key differences:")
        print("  - SGX uses enclaves with MRENCLAVE/MRSIGNER measurements")
        print("  - TDX uses trust domains with MRTD/MRCONFIGID measurements") 
        print("  - TDX quotes are typically larger and have different structure")
        print("  - Both use DCAP for remote attestation")

if __name__ == "__main__":
    test_tdx_dcap_with_emulator()
    compare_sgx_and_tdx()