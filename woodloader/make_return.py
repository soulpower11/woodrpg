#!/usr/bin/env python3
"""make_return.py return9.bin loader7.bin out.nds : the program that a reset of a game starts, see README.md

Only a header and the loader of Wood. Without names from a launcher it takes the one in __rpg/woodLauncher.txt."""
import struct, sys

def crc16(data):
    crc = 0xffff
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = crc >> 1 ^ (0xa001 if crc & 1 else 0)
    return crc

def pad(data):
    return data + bytes(-len(data) % 512)

arm9, arm7 = (pad(open(name, 'rb').read()) for name in sys.argv[1:3])
head = bytearray(512)
head[0:12] = b'WOOD RETURN\0'
head[12:16] = b'####' # homebrew
struct.pack_into('<8I', head, 0x20, 512, 0x2000000, 0x2000000, len(arm9), 512 + len(arm9), 0x23fa000, 0x23fa000, len(arm7))
struct.pack_into('<I', head, 0x60, 0x00406000)
struct.pack_into('<2I', head, 0x80, 512 + len(arm9) + len(arm7), 0x200)
struct.pack_into('<H', head, 0x15e, crc16(head[:0x15e]))
open(sys.argv[3], 'wb').write(head + arm9 + arm7)
