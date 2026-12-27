#!/usr/bin/env python3
# Makes the boot file for the R4 SDHC: Wood, and the programs for the controller of the card (folder r4sdhc). usage: pack_r4sdhc.py wood.nds out
import os,sys
wood=open(sys.argv[1],'rb').read()
assert len(wood)<=0x24c000,'too big, the programs for the controller start there'
f=bytearray(7028736) # as big as the stock file
f[:len(wood)]=wood
# There are three kinds of hardware with the same name. The start program in each card takes its own program: place and number of blocks are
# fixed. Each block of 512 bytes is xored with its number
for kind,at,blocks in (('a',0x24c000,0x14),('b',0x24e800,0x1e),('c',0x252400,0x18)):
    p=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'r4sdhc','own_'+kind+'.bin'),'rb').read()
    assert len(p)<=blocks*512
    p=p.ljust(blocks*512,b'\0')
    for i in range(blocks): f[at+i*512:at+i*512+512]=bytes(b^i for b in p[i*512:i*512+512])
open(sys.argv[2],'wb').write(f)
