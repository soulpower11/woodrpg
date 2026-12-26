#!/usr/bin/env python3
"""Turns ndstool's output into an Ace3DS+ menu image (run r4denc -k 0x4002 on the result).
usage: mkace.py menu.nds [title4]"""
import struct,sys
def crc(x):
    c=0xffff
    for v in x:
        c^=v
        for _ in range(8): c=(c>>1)^0xa001 if c&1 else c>>1
    return c
p=sys.argv[1];h=bytearray(open(p,'rb').read())
h[0:4]=(sys.argv[2] if len(sys.argv)>2 else 'ACEP').encode();h[0x10:0x12]=b'##'
struct.pack_into('<2I',h,0x60,0x007f7fff,0x203f1fff);struct.pack_into('<H',h,0x6c,0)
struct.pack_into('<H',h,0x15e,crc(h[:0x15e]));open(p,'wb').write(h)
