#!/usr/bin/env python3
"""Packs a file for the LZ77 function of the bios. usage: lz.py in out
The kernel of the card has to stay smaller than the official one (427072 bytes for Ace3DS+)."""
import sys
def pack(d):
    n=len(d);out=bytearray((0x10|n<<8).to_bytes(4,'little'));seen={};i=0
    while i<n:
        flags=0;part=bytearray()
        for bit in range(8):
            if i>=n: break
            best=0;where=0
            for j in reversed(seen.get(d[i:i+3],())[-96:]):
                if i-j>4096: break
                if i-j<2: continue
                k=3
                while k<18 and i+k<n and d[j+k]==d[i+k]: k+=1
                if k>best:
                    best=k;where=j
                    if k==18: break
            step=1
            if best>=3 and i+3<=n:
                flags|=0x80>>bit;step=best
                v=(best-3)<<12|(i-where-1);part+=bytes((v>>8,v&255))
            else: part.append(d[i])
            for k in range(i,i+step): seen.setdefault(d[k:k+3],[]).append(k)
            i+=step
        out.append(flags);out+=part
    return bytes(out)+bytes(-len(out)%4)
def unpack(d):
    n=int.from_bytes(d[1:4],'little');out=bytearray();p=4
    while len(out)<n:
        f=d[p];p+=1
        for b in range(8):
            if len(out)>=n: break
            if f&(0x80>>b):
                v=d[p]<<8|d[p+1];p+=2
                for _ in range((v>>12)+3): out.append(out[-1-(v&4095)])
            else: out.append(d[p]);p+=1
    return bytes(out)
if __name__=='__main__':
    data=open(sys.argv[1],'rb').read();res=pack(data);assert unpack(res)==data
    open(sys.argv[2],'wb').write(res);print('  LZ      %s %d -> %d'%(sys.argv[2],len(data),len(res)))
