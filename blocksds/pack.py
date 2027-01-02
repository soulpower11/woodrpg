#!/usr/bin/env python3
"""Turns output of ndstool into a menu image for Ace3DS+ (r4denc.py -k 0x4002 encrypts it).
usage: pack.py menu.nds code
Without code only the start address is changed, for cards which start a normal .nds file (TTMENU.DAT of DSTT, SCFW.SC of DSONE SDHC).
With an address after it the program is loaded and started there. Code - changes the timing of the card too, but not the name (EZDS.dat of EZ-Flash Parallel).
Code edge: address and header as in other homebrew, for a start from the menu of the EDGE.
Code ak2: header as in all kernels which are known to work on Acekard 2, R4iTT and their relatives. The card with the label
r4ids.com clears the first 16 bytes of the arm7 program before it runs (seen in a test on the card), so there is empty space in front of it."""
import struct,sys
def crc(data):
    c=0xffff
    for v in data:
        c^=v
        for _ in range(8): c=(c>>1)^0xa001 if c&1 else c>>1
    return c
def onePlace(d,places=1,locked=False):
    # Programs which start Wood can write their driver into the place of 32 KB, see arm9/filesystem.c. The driver of Wood has the same mark, but no place:
    # nds-miniboot stopped with "Not enough space" and the menu of CycloDS wrote over other data ("data abort"). So this mark is cleared
    # places=0: no place at all, for N-Card: only the driver of Wood protects the start of the card
    # locked: the mark is the one of the tool dldinoap, for EZ-Flash Parallel. Its start program would write a driver into the place which can only
    # read, see libioezp/README.md. The same tool takes it away again
    mark=b'\xed\xa5\x8d\xbf Chishm\0';at=0;found=0
    while (at:=d.find(mark,at))>=0:
        if places and d[at+15]==15:
            found+=1
            if locked: d[at:at+4]=b'NOAP'
        else: d[at:at+4]=bytes(4)
        at+=16
    assert found==places
def main():
  path=sys.argv[1];code=sys.argv[2] if len(sys.argv)>2 else None;start=int(sys.argv[3],0) if len(sys.argv)>3 else None
  d=bytearray(open(path,'rb').read())
  offset,real,base,size=struct.unpack_from('<4I',d,0x20)
  onePlace(d,0 if code=='ncard' else 1,code=='ezp')
  if code in ('ezp','ncard'): code='-'
  if code=='edge':
      # the menu of the EDGE stops with "data abort" when the program is loaded to another address
      front=base-0x2000000;more=(front+0x1ff)&~0x1ff
      d[offset:offset+size]=bytes(front)+d[offset:offset+size]+bytes(more-front)
      for at in (0x30,0x40,0x48,0x68,0x80):
          v=struct.unpack_from('<I',d,at)[0]
          if v: struct.pack_into('<I',d,at,v+more)
      base=0x2000000;size+=front
      struct.pack_into('<2I',d,0x28,base,size);struct.pack_into('<2I',d,0x60,0x00586000,0x001808f8);struct.pack_into('<H',d,0x6c,0x51e)
      code=None;real=base # the start address stays as it is, in front of it is empty space
  entry=real
  if start:
      # Some cards want this address for the load and the start of the program. Everything before the real start is empty:
      # there is place for a jump, and the program can be moved in the file if it has to be loaded to a higher address
      if start<base:
          # lower address: empty space in front of the program, everything behind it moves
          front=base-start;assert not front&3
          more=(front+0x1ff)&~0x1ff
          d[offset:offset+size]=bytes(front)+d[offset:offset+size]+bytes(more-front)
          for at in (0x30,0x40,0x48,0x68,0x80):
              v=struct.unpack_from('<I',d,at)[0]
              if v: struct.pack_into('<I',d,at,v+more)
          base=start;size+=front
      move=start-base
      assert 0<=move<=real-base and not any(d[offset:offset+move])
      d[offset:offset+size]=d[offset+move:offset+size]+bytes(move)
      base=start;size-=move
      struct.pack_into('<2I',d,0x28,base,size)
      assert start==real or d[offset:offset+4]==b'\0\0\0\0'
      if start!=real: struct.pack_into('<I',d,offset,0xea000000|(((real-start-8)>>2)&0xffffff))
      if code!='ak2' or start!=0x2000800: struct.pack_into('<I',d,0x24,start) # r4ids.com starts at 0x2001000, whatever is here
  elif entry!=base:
      # start address is equal to load address in the original kernel, put a jump there
      assert d[offset:offset+4]==b'\0\0\0\0'
      struct.pack_into('<I',d,offset,0xea000000|(((entry-base-8)>>2)&0xffffff))
      struct.pack_into('<I',d,0x24,base)
  if code=='ak2':
      # zeros are no operation for the processor, and the program does not depend on its address
      at,run,load,length=struct.unpack_from('<4I',d,0x30);assert run==load
      d[at:at+length]=bytes(0x40)+d[at:at+length]+bytes(0x1c0);struct.pack_into('<I',d,0x3c,length+0x40)
      for i in (0x40,0x48,0x68,0x80):
          v=struct.unpack_from('<I',d,i)[0]
          if v: struct.pack_into('<I',d,i,v+0x200)
      d[0:12]=bytes.fromhex('2e0000ea0000000000000000');d[0xac:0xb0]=b'PASS'
      struct.pack_into('<2I',d,0x60,0x00586000,0x001808f8);struct.pack_into('<2H',d,0x6c,0,0)
  elif code:
      if code!='-': d[0:4]=code.encode();d[0x10:0x12]=b'##'
      struct.pack_into('<2I',d,0x60,0x007f7fff,0x203f1fff);struct.pack_into('<H',d,0x6c,0)
  struct.pack_into('<H',d,0x15e,crc(d[:0x15e]))
  open(path,'wb').write(d)
if __name__=='__main__': main()
