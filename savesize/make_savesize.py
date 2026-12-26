#!/usr/bin/env python3
"""make_savesize.py out : writes savesize.bin, the table of save sizes for the menu (see README.md)

8 bytes for each game, sorted by rom version, then by game code: code (4), rom version, save type, 0, 0.
Save types are the ones of SAVE_TYPE in akmenu4/arm9/source/savemngr.h
"""
import os, struct, sys

TYPES = {0: 1, 512: 2, 8192: 3, 65536: 4, 131072: 10, 262144: 5, 524288: 6, 1048576: 7,
         2097152: 11, 4194304: 12, 8388608: 13}

def rows(name):
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), name)
    with open(path, encoding='utf-8-sig') as f:
        for number, line in enumerate(f):
            if number and line.strip():
                yield line.strip().split(';')

sizes = {row[0]: int(row[2], 0) for row in rows('savelist.csv')}
for code, size in rows('larger.csv'):
    sizes[code] = max(sizes.get(code, 0), int(size, 0))

table = []
for code, size in sizes.items():
    if size in TYPES: # other sizes (32M NAND) are not possible, menu takes the default
        raw = code.encode('ascii')
        assert len(raw) == 4, code
        table.append((struct.unpack('<I', raw)[0], struct.pack('<4sBBH', raw, 0, TYPES[size], 0)))
table.sort()
with open(sys.argv[1], 'wb') as f:
    f.write(b''.join(entry for _, entry in table))
print('savesize.bin: %d games' % len(table))
