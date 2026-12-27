#!/usr/bin/env python3
# Makes the file with the programs for the controller of the card (folder r4sdhc): _AX_MENU.DAT for N5, _R4__III.DAT for its clones r4dsl.net and
# r4-dsl.net. usage: pack_n5.py n5|r4dsl out
import os,sys
f=bytearray(2157056) # as big as the stock file
# The start program in the card takes one of three places, all have 30 blocks of 512 bytes. Each byte is xored with its number + a value
# N5: three kinds of hardware. In the stock file of the clones the first two places hold the same program
kinds={'n5':(('n5d',0,0),('n5b',0x3c00,5),('n5c',0x140c00,5)),'r4dsl':(('n5b',0,4),('n5b',0x3c00,4),('n5c',0x140c00,4))}
for kind,at,key in kinds[sys.argv[1]]:
    p=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'r4sdhc','own_'+kind+'.bin'),'rb').read()
    assert len(p)<=0x3c00
    f[at:at+0x3c00]=bytes(b^(i+key&255) for i,b in enumerate(p.ljust(0x3c00,b'\0')))
open(sys.argv[2],'wb').write(f)
