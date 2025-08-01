#!/usr/bin/env python3
"""
DCAP Quote Validation Demo

This script creates a mock DCAP quote for testing the Rust DCAP validation.
"""

import struct
import subprocess
import tempfile
import os

def create_mock_sgx_quote():
    """Create a simplified mock SGX quote for testing"""
    
    # SGX Quote Header (simplified)
    version = 3
    attestation_key_type = 2  # ECDSA-P256
    tee_type = 0x00000000    # SGX
    qe_svn = bytes([1, 0])
    pce_svn = bytes([1, 0])
    qe_vendor_id = b'\x93\x9A\x72\x33\xF7\x9C\x4C\xA9\x94\x0A\x0D\xB3\x95\x7F\x06\x07'
    user_data = b'\x00' * 20
    
    # Report Body (simplified)
    cpu_svn = b'\x01' * 16
    misc_select = 0
    attributes = b'\x07\x00\x00\x00\x00\x00\x00\x00\xFF\x01\x00\x00\x00\x00\x00\x00'
    
    # Mock measurements - these would come from actual TEE
    mr_enclave = bytes([0x42] * 32)  # Mock MRENCLAVE
    mr_signer = bytes([0x43] * 32)   # Mock MRSIGNER
    
    isv_prod_id = 1
    isv_svn = 2
    report_data = b'\x00' * 64
    
    # Pack the quote structure
    quote_header = struct.pack('<HHII2s2s16s20s',
                              version, attestation_key_type, tee_type, 0,
                              qe_svn, pce_svn, qe_vendor_id, user_data)
    
    report_body = struct.pack('<16sI16s32s32sHH64s',
                             cpu_svn, misc_select, attributes,
                             mr_enclave, mr_signer,
                             isv_prod_id, isv_svn, report_data)
    
    # Mock signature (would be real ECDSA signature in production)
    signature_len = 64
    signature = b'\x30\x44' + b'\x02\x20' + b'\x11' * 32 + b'\x02\x20' + b'\x22' * 32
    
    quote = quote_header + report_body + struct.pack('<I', signature_len) + signature
    
    return quote

def create_key_request_message(quote):
    """Create a KEY_REQUEST message containing the quote (no collateral for mock demo)"""
    
    # Protocol header
    magic = b"MROT"
    version = 0x0100  # Version 1.0
    msg_type = 0x0010  # MSG_TYPE_KEY_REQUEST
    sequence = 1
    
    # Key request payload
    quote_type = 1  # TEE_TYPE_SGX
    quote_length = len(quote)
    collateral_length = 0  # No collateral for mock demo
    key_id = b'demo_key_id_1234'  # 16 bytes
    nonce = b'\x99' * 32  # 32 bytes nonce
    
    # Calculate total payload length
    payload_length = 4 + 4 + 4 + 16 + 32 + quote_length  # quote_type + quote_length + collateral_length + key_id + nonce + quote
    
    header = struct.pack('<4sHHII', magic, version, msg_type, payload_length, sequence)
    payload = struct.pack('<III16s32s', quote_type, quote_length, collateral_length, key_id, nonce) + quote
    
    return header + payload

def test_dcap_with_emulator():
    """Test DCAP quote validation with the MCU-RoT emulator"""
    
    print("=== DCAP Quote Validation Demo ===")
    
    # Create mock SGX quote
    quote = create_mock_sgx_quote()
    print(f"Created mock SGX quote ({len(quote)} bytes)")
    print("Mock quote contains:")
    print(f"  - MRENCLAVE: {quote[112:144].hex()}")
    print(f"  - MRSIGNER:  {quote[144:176].hex()}")
    print(f"  - ISV_PROD_ID: {struct.unpack('<H', quote[176:178])[0]}")
    print(f"  - ISV_SVN: {struct.unpack('<H', quote[178:180])[0]}")
    
    # Create KEY_REQUEST message
    message = create_key_request_message(quote)
    print(f"\nCreated KEY_REQUEST message ({len(message)} bytes)")
    
    # Write message to temporary file
    with tempfile.NamedTemporaryFile(mode='wb', delete=False) as f:
        f.write(message)
        input_file = f.name
    
    try:
        print(f"\nTesting with MCU-RoT emulator...")
        
        # Test with regular emulator (stub validation)
        print("\n--- Testing with stub validation ---")
        result = subprocess.run(['./mcu_rot'], 
                              stdin=open(input_file, 'rb'),
                              stdout=subprocess.PIPE, 
                              stderr=subprocess.PIPE,
                              timeout=5,
                              cwd='build')
        
        print("STDERR (debug output):")
        print(result.stderr.decode('utf-8', errors='ignore'))
        
        if result.stdout:
            print(f"STDOUT: {len(result.stdout)} bytes of binary response")
            print("Raw response bytes:", ' '.join(f'{b:02x}' for b in result.stdout[:32]))
        
        # Test with Rust crypto emulator (if available)
        if os.path.exists('build_rust/mcu_rot'):
            print("\n--- Testing with Rust DCAP validation ---")
            result = subprocess.run(['./mcu_rot'], 
                                  stdin=open(input_file, 'rb'),
                                  stdout=subprocess.PIPE, 
                                  stderr=subprocess.PIPE,
                                  timeout=5,
                                  cwd='build_rust')
            
            print("STDERR (debug output):")
            print(result.stderr.decode('utf-8', errors='ignore'))
            
            if result.stdout:
                print(f"STDOUT: {len(result.stdout)} bytes of binary response")
        else:
            print("\n--- Rust build not found, skipping Rust DCAP test ---")
            print("Run './build_with_rust.sh' to build with Rust crypto support")
            
    except subprocess.TimeoutExpired:
        print("Process timed out (expected for this demo)")
    except FileNotFoundError:
        print("Error: mcu_rot executable not found. Please build the project first.")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        # Clean up
        try:
            os.unlink(input_file)
        except:
            pass

if __name__ == "__main__":
    test_dcap_with_emulator()