#!/bin/sh
# Builds own_*.bin, the programs for the controller of the R4 SDHC (a, b, c), of N5 and its clones (n5b, n5c) and of N5 only (n5d). Needs sdcc (made with 4.2).
# Only needed after a change, the results are in the repository: a, b and c are the ones that were tested on real cards
set -e
cd "$(dirname "$0")"; T=$(mktemp -d)
for v in ${*:-a b c n5b n5c n5d}; do
  X="--xram-loc 0x0c00"; D=
  case $v in a) X="--xram-loc 0x6b00"; D=-DCARD_A;; *c) D=-DCARD_C;; *d) D=-DCARD_D;; esac
  if [ -f bus_$v.asm ]; then cp bus_$v.asm $T/bus.asm; else sed "/^	.area	HOME/e cat pins_$v.asm" bus.asm > $T/bus.asm; fi
  sdas8051 -losg $T/bus.rel $T/bus.asm
  sdcc -mmcs51 --model-small --opt-code-speed --std-c99 $D -c card.c -o $T/card.rel
  sdcc -mmcs51 --model-small --code-loc 0 $X --xram-size 0x200 --iram-size 0x80 $T/bus.rel $T/card.rel -o $T/card.ihx
  python3 - $T/card.ihx own_$v.bin <<'P'
import sys
d={}
for l in open(sys.argv[1]):
    b=bytes.fromhex(l.strip()[1:])
    if b[3]==0:
        for i,c in enumerate(b[4:4+b[0]]): d[b[1]*256+b[2]+i]=c
open(sys.argv[2],'wb').write(bytes(d.get(i,0) for i in range(max(d)+1)))
P
  echo "own_$v.bin: $(wc -c < own_$v.bin) bytes"
done
rm -r "$T"
