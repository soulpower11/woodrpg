#!/usr/bin/env python3
"""Makes the font inside of the menu, for a memory card without __rpg/fonts. usage: font.py in.bdf out
All letters before U+3000: Latin, Greek, Cyrillic and signs. Same layout as cFontPcf::SGlyph"""
import re,struct,sys
text=open(sys.argv[1],encoding='latin1').read()
ascent,descent=(int(re.search(r'FONT_%s (\d+)'%n,text)[1]) for n in ('ASCENT','DESCENT'))
glyphs=[];data=bytearray()
for m in sorted(re.finditer(r'ENCODING (\d+)\n.*?DWIDTH (\d+) \d+\nBBX (\d+) (\d+) (-?\d+) (-?\d+)\nBITMAP\n(.*?)ENDCHAR',text,re.S),key=lambda m:int(m[1])):
    code,step,w,h,x,y=map(int,m.groups()[:6])
    if code>=0x3000: continue
    glyphs.append(struct.pack('<IHBBbbbb',len(data),code,step,0,x,x+w,y+h,-y))
    if not w: continue
    for row in m[7].split(): data+=bytes(int('{:08b}'.format(b)[::-1],2) for b in bytes.fromhex(row)[:(w+7)//8])
open(sys.argv[2],'wb').write(struct.pack('<HHHH',len(glyphs),ascent,descent,0)+b''.join(glyphs)+data)
print('  FONT    %s, %d letters'%(sys.argv[2],len(glyphs)))
