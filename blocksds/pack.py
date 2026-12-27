#!/usr/bin/env python3
"""Turns output of ndstool into a menu image for Ace3DS+ (r4denc.py -k 0x4002 encrypts it).
usage: pack.py menu.nds code
Without code only the start address is changed, for cards which start a normal .nds file (TTMENU.DAT of DSTT, SCFW.SC of DSONE SDHC).
Code - changes the timing of the card too, but not the name (EZDS.dat of EZ-Flash Parallel)."""
import struct,sys
def crc(data):
    c=0xffff
    for v in data:
        c^=v
        for _ in range(8): c=(c>>1)^0xa001 if c&1 else c>>1
    return c
def main():
  path=sys.argv[1];code=sys.argv[2] if len(sys.argv)>2 else None
  d=bytearray(open(path,'rb').read())
  offset,entry,base,size=struct.unpack_from('<4I',d,0x20)
  if entry!=base:
      # start address is equal to load address in the original kernel, put a jump there
      assert d[offset:offset+4]==b'\0\0\0\0'
      struct.pack_into('<I',d,offset,0xea000000|(((entry-base-8)>>2)&0xffffff))
      struct.pack_into('<I',d,0x24,base)
  if code:
      if code!='-': d[0:4]=code.encode();d[0x10:0x12]=b'##'
      struct.pack_into('<2I',d,0x60,0x007f7fff,0x203f1fff);struct.pack_into('<H',d,0x6c,0)
  struct.pack_into('<H',d,0x15e,crc(d[:0x15e]))
  open(path,'wb').write(d)
if __name__=='__main__': main()
