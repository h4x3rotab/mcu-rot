#!/usr/bin/env python3
"""
Simple test client for MCU-RoT emulator
"""

import struct
import subprocess
import time

def create_hello_message():
    """Create a HELLO message"""
    # Protocol header
    magic = b"MROT"
    version = 0x0100  # Version 1.0
    msg_type = 0x0001  # MSG_TYPE_HELLO
    length = 10  # 2 bytes client_version + 8 bytes features
    sequence = 1
    
    # Hello payload
    client_version = 0x0100
    features = b'\x00' * 8
    
    header = struct.pack('<4sHHII', magic, version, msg_type, length, sequence)
    payload = struct.pack('<H8s', client_version, features)
    
    return header + payload

def parse_response(data):
    """Parse response message"""
    if len(data) < 16:
        return None
    
    magic, version, msg_type, length, sequence = struct.unpack('<4sHHII', data[:16])
    
    return {
        'magic': magic,
        'version': version,
        'msg_type': msg_type,
        'length': length,
        'sequence': sequence,
        'payload': data[16:16+length] if length > 0 else b''
    }

def test_mcu_rot():
    """Test the MCU-RoT emulator"""
    print("Testing MCU-RoT emulator...")
    
    # Start the emulator
    process = subprocess.Popen(['./mcu_rot'], 
                              stdin=subprocess.PIPE, 
                              stdout=subprocess.PIPE, 
                              stderr=subprocess.PIPE,
                              cwd='/home/h4x/workspace/mcu-rot/build')
    
    try:
        # Send HELLO message
        hello_msg = create_hello_message()
        print(f"Sending HELLO message ({len(hello_msg)} bytes)")
        
        process.stdin.write(hello_msg)
        process.stdin.flush()
        
        # Wait for response
        time.sleep(0.1)
        
        # Read response header first
        response_header = process.stdout.read(16)
        print(f"Read {len(response_header)} bytes:")
        if response_header:
            print("Raw response bytes:", ' '.join(f'{b:02x}' for b in response_header))
        
        if len(response_header) == 16:
            response_info = parse_response(response_header)
            print(f"Received response: type=0x{response_info['msg_type']:04x}, length={response_info['length']}")
            
            # Read payload if present
            if response_info['length'] > 0:
                payload = process.stdout.read(response_info['length'])
                print(f"Response payload: {len(payload)} bytes")
            
            if response_info['msg_type'] == 0x0002:  # MSG_TYPE_CHALLENGE
                print("✓ Successfully received CHALLENGE response")
            else:
                print(f"? Unexpected response type: 0x{response_info['msg_type']:04x}")
        else:
            print("✗ No response received")
            
    except Exception as e:
        print(f"Error: {e}")
    finally:
        # Terminate the process
        process.terminate()
        try:
            process.wait(timeout=1)
        except subprocess.TimeoutExpired:
            process.kill()
    
    print("Test completed")

if __name__ == "__main__":
    test_mcu_rot()