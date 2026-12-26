#!/usr/bin/env python3
"""Encrypts a menu image for the card. usage: r4denc.py [-k key] in out
Each sector of 512 bytes has its own start value: number of the sector ^ key. The next one depends on the encrypted byte."""
import sys
OUT=[(14,7),(12,6),(11,5),(9,4),(7,3),(6,2),(1,1),(0,0)] #bits of the state -> bits of the byte to xor
STATE=[(23,15,'x'),(22,14,'k'),(21,13,'k'),(20,12,'k'),(19,11,'k'),(18,10,'k')]
def tables():
    low=bytes(sum(1<<b for a,b in OUT if v>>a&1) for v in range(256))
    high=bytes(sum(1<<b for a,b in OUT if v<<8>>a&1) for v in range(256))
    def step(v):
        k=v<<16;x=k
        for s in (1,2,4,8,16): x^=x>>s
        bit=lambda w,n: w>>n&1
        r=sum(bit(x if w=='x' else k,a)<<b for a,b,w in STATE)
        r|=(bit(k,17)^bit(x,31))<<9|(bit(k,16)^bit(x,30))<<8
        for b in range(7,1,-1): r|=(bit(k,b+23)^bit(k,b+22))<<b
        return r|(bit(k,25)^bit(x,26))<<1|(bit(k,24)^bit(x,25))
    zero=step(0) #every bit is a xor of bits, so both halves can be looked up
    return low,high,[step(v)^zero for v in range(256)],[step(v<<8) for v in range(256)]
def encrypt(data,key):
    low,high,lo,hi=tables();out=bytearray(data+bytes(-len(data)%512))
    for pos in range(0,len(out),512):
        state=(pos//512&0xffff)^key
        for i in range(pos,pos+512):
            c=out[i]=out[i]^low[state&255]^high[state>>8]
            state^=c<<8
            state=lo[state&255]^hi[state>>8]
    return bytes(out)
if __name__=='__main__':
    a=sys.argv[1:];key=0x484a
    if len(a)==4 and a[0]=='-k': key=int(a[1],0);a=a[2:]
    if len(a)!=2: sys.exit(__doc__)
    open(a[1],'wb').write(encrypt(open(a[0],'rb').read(),key))
