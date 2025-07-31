#!/usr/bin/env python3
"""
Debug test to see raw bytes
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

def debug_message():
    """Debug the message format"""
    msg = create_hello_message()
    print(f"Message length: {len(msg)} bytes")
    print("Raw bytes:")
    for i in range(0, len(msg), 16):
        chunk = msg[i:i+16]
        hex_str = ' '.join(f'{b:02x}' for b in chunk)
        print(f"  {i:04x}: {hex_str}")
    
    # Parse header manually
    print("\nHeader fields:")
    magic, version, msg_type, length, sequence = struct.unpack('<4sHHII', msg[:16])
    print(f"  Magic: {magic}")
    print(f"  Version: 0x{version:04x}")
    print(f"  Message Type: 0x{msg_type:04x}")
    print(f"  Length: {length}")
    print(f"  Sequence: {sequence}")

if __name__ == "__main__":
    debug_message()