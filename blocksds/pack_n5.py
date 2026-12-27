#!/usr/bin/env python3
# Makes _R4__III.DAT for the cards of r4dsl.net and r4-dsl.net (clones of N5): the programs for the controller of the card (folder r4sdhc). usage: pack_n5.py out
import os,sys
f=bytearray(2157056) # as big as the stock file
# The card takes one of three places, all have 30 blocks of 512 bytes. In the stock file the first two hold the same program, for hardware like B
# of the R4 SDHC, the third is for hardware like C. Each byte is xored with its number + 4
for kind,at in (('n5b',0),('n5b',0x3c00),('n5c',0x140c00)):
    p=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'r4sdhc','own_'+kind+'.bin'),'rb').read()
    assert len(p)<=0x3c00
    f[at:at+0x3c00]=bytes(b^(i+4&255) for i,b in enumerate(p.ljust(0x3c00,b'\0')))
open(sys.argv[1],'wb').write(f)
