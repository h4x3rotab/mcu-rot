#!/usr/bin/env python3
"""
Simple test using files instead of pipes
"""

import struct
import tempfile
import subprocess
import os

def create_hello_message():
    """Create a HELLO message"""
    magic = b"MROT"
    version = 0x0100
    msg_type = 0x0001
    length = 10
    sequence = 1
    
    client_version = 0x0100
    features = b'\x00' * 8
    
    header = struct.pack('<4sHHII', magic, version, msg_type, length, sequence)
    payload = struct.pack('<H8s', client_version, features)
    
    return header + payload

def test_with_files():
    """Test using temporary files"""
    hello_msg = create_hello_message()
    
    print(f"Creating test message ({len(hello_msg)} bytes)")
    print("Raw bytes:", ' '.join(f'{b:02x}' for b in hello_msg))
    
    # Write to temporary file
    with tempfile.NamedTemporaryFile(mode='wb', delete=False) as f:
        f.write(hello_msg)
        input_file = f.name
    
    try:
        # Run the emulator with file input
        with open(input_file, 'rb') as infile:
            result = subprocess.run(['./mcu_rot'], 
                                  stdin=infile, 
                                  stdout=subprocess.PIPE, 
                                  stderr=subprocess.PIPE,
                                  timeout=5)
        
        print("STDOUT:")
        print(result.stdout.decode('utf-8', errors='ignore'))
        print("STDERR:")
        print(result.stderr.decode('utf-8', errors='ignore'))
        
        # Also check for binary output
        if result.stdout:
            print("Raw stdout bytes:", ' '.join(f'{b:02x}' for b in result.stdout[:32]))
            
    except subprocess.TimeoutExpired:
        print("Process timed out")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        # Clean up
        try:
            os.unlink(input_file)
        except:
            pass

if __name__ == "__main__":
    test_with_files()