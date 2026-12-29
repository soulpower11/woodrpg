#!/usr/bin/env python3
"""Turns output of ndstool into R4.DAT for r4i-sdhc.com and r4isdhc.com (2014+) cards.
usage: pack_r4dat.py menu.nds R4.DAT

The card starts the program only if there is a jump to 0x02000450 at 0x02000000 and a call of 0x02000218
at 0x020000ec, and it wants a size of at least 0x69c70. Found by Taiju Yamada and lifehackerhansol,
https://github.com/lifehackerhansol/flashcard-bootstrap (r4i_sdhc_pad.s is 0BSD)."""
import struct,sys
from pack import crc,onePlace
BASE,LOAD,SIZE=0x2000000,0x2000450,0x69c70
d=bytearray(open(sys.argv[1],'rb').read());onePlace(d)
o9,entry,base,n9,o7,entry7,base7,n7=struct.unpack_from('<8I',d,0x20);banner=struct.unpack_from('<I',d,0x68)[0]
assert base==LOAD
jump=lambda op,at,to:struct.pack('<I',op|((to-at-8)>>2)&0xffffff)
pad=bytearray(LOAD-BASE);pad[0:4]=jump(0xea000000,BASE,LOAD);pad[0xec:0xf0]=jump(0xeb000000,BASE+0xec,0x2000218)
arm9=bytearray(d[o9:o9+n9])
if entry!=LOAD:
    assert arm9[0:4]==b'\0\0\0\0'
    arm9[0:4]=jump(0xea000000,LOAD,entry)
arm9=pad+arm9;arm9+=bytes(max(0,SIZE-len(arm9)))
align=lambda b:b+bytes(-len(b)%0x200)
h=bytearray(d[:0x200]);out=bytes(h)+align(arm9)
struct.pack_into('<4I',h,0x20,0x200,LOAD,BASE,len(arm9))
p7=len(out);out+=align(d[o7:o7+n7]);pb=len(out);out+=align(d[banner:banner+0x840])
struct.pack_into('<4I',h,0x30,p7,entry7,base7,n7);struct.pack_into('<I',h,0x68,pb);struct.pack_into('<I',h,0x80,len(out))
struct.pack_into('<H',h,0x15e,crc(h[:0x15e]))
open(sys.argv[2],'wb').write(bytes(h)+out[0x200:])
