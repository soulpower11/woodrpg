#!/usr/bin/env python3
"""Puts a label into the last 32 bytes of a boot file, after it is encrypted: Wood finds itself by it, see akloader/share/kernelfile.h.
usage: label.py file card"""
import struct,sys
from pack import crc
d=bytearray(open(sys.argv[1],'rb').read());label=('Wood R.P.G. for '+sys.argv[2]).encode();assert len(label)<=32
free=False
if struct.unpack_from('<H',d,0x15e)[0]==crc(d[:0x15e]): # not encrypted. If the end is empty space, the size stays as it is
    o9,_,_,n9,o7,_,_,n7=struct.unpack_from('<8I',d,0x20);banner=struct.unpack_from('<I',d,0x68)[0]
    free=max(o9+n9,o7+n7,banner+0x840 if banner else 0)<=len(d)-32 and not any(d[-32:])
if not free: d+=bytes(-len(d)%512+512)
d[-32:]=label.ljust(32,b'\0')
open(sys.argv[1],'wb').write(d)
