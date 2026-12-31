#!/usr/bin/env python3
"""Makes font.h (Latin-1, the button signs and an arrow) from ../../../fonts/liberation.bdf"""
import re,os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
src=open('../../../fonts/liberation.bdf',encoding='latin1').read()
A=int(re.search(r'FONT_ASCENT (\d+)',src)[1]);H=11
g={}
for m in re.finditer(r'ENCODING (\d+)\n.*?DWIDTH (\d+) \d+\nBBX (\d+) (\d+) (-?\d+) (-?\d+)\nBITMAP\n(.*?)ENDCHAR',src,re.S):
    c,dw,w,h,x0,y0=map(int,m.groups()[:6])
    if not 32<=c<256 and c!=0x2193: continue
    rows=[0]*H
    for r,l in enumerate(m[7].split()):
        y=A-(y0+h)+r;v=int(l,16)<<(16-len(l)*4)
        if 0<=y<H: rows[y]=(v>>x0 if x0>=0 else v<<-x0)&0xffff
    g[c]=(dw,rows)
S={1:"..#####.. .#######. ####.#### ###.#.### ###.#.### ##.....## ##.###.## .#######. ..#####..",
2:"..#####.. .#######. ##....### ##.###.## ##....### ##.###.## ##....### .#######. ..#####..",
3:"..#####.. .#######. ##.###.## ###.#.### ####.#### ###.#.### ##.###.## .#######. ..#####..",
4:"..#####.. .#######. ##.###.## ###.#.### ####.#### ####.#### ####.#### .#######. ..#####..",
5:"...###### ..####### .##.##### ###.##### ###.##### ###.##### ###....## ######### #########"}
for c,t in S.items(): g[c]=(10,[sum(1<<(15-i) for i,x in enumerate(r) if x=='#') for r in t.split()]+[0]*(H-9))
q=g[63]
with open('font.h','w') as f:
    f.write('// made by make_font.py\n#define FONT_HEIGHT %d\nstatic const struct {u16 width,row[FONT_HEIGHT];} font[]={\n'%H)
    codes=list(range(1,6))+list(range(32,127))+list(range(160,256))+[0x2193]
    for c in codes:
        w,r=g.get(c,q);f.write('{%d,{%s}},\n'%(w,','.join('0x%x'%x for x in r)))
    f.write('};\n')
print(len(codes),'glyphs')
