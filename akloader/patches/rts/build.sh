#!/bin/sh
# Builds the code of save states for a card into ../../arm9/data/<card>: rts_stub.bin (loader),
# and <card>/rts_engine.bin (menu)
cd "$(dirname "$0")" || exit 1
C=${1:-dstt}; P=arm-none-eabi-; OUT=../../arm9/data/$C; T=$(mktemp -d); mkdir -p $C
# The menu only fits with the compiler of BlocksDS (E). The loader is made with the normal one (P), but not for EZ-Flash Parallel and EDGE.
# The files in the repository are made in this way
D=$C; [ $C = cyclods ] && D="edge -D_KERNEL_cyclods" # hardware of EDGE, other commands
[ $C = r4-dsl ] && D="r4ds -DCARD_PLAIN" # like R4 SDHC, commands are not encrypted
E=${WONDERFUL_TOOLCHAIN:-/opt/wonderful}/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
case $C in ezp|edge|cyclods) P=$E;; esac
for f in $P $E; do command -v ${f}gcc > /dev/null || { echo "${f}gcc is missing"; exit 1; }; done
F="-Os -ffreestanding -nostdlib -fomit-frame-pointer -fno-builtin -fno-tree-loop-distribute-patterns -fno-jump-tables -Wall -Wno-unused-function -DCARD_$D"
# N-Card: a second time for games with a small program, see RTS_LOW in rts.h
if [ $C = ncard ] && [ -z "$LOW" ]; then rm -r $T; LOW=1 sh ./build.sh ncard || exit 1; exec env LOW=0 sh ./build.sh ncard; fi
L=; [ "$LOW" = 1 ] && { L=_low; F="$F -DRTS_LOW"; }
set -e
X=0x2200000; [ $C = ncard ] && { X=0x2010000; P=$E; }; [ -n "$L" ] && X=0x2001000
W=0x220d100; case $C in ezp) W=0x220dc00;; dspico|r4ds|r4-dsl|edge|cyclods) W=0x220da00;; ncard) W=$(printf 0x%x $((X+0xd100)));; esac # see WORK in draw.h
${P}gcc -c -mcpu=arm946e-s -mthumb-interwork -Wa,--defsym,RTS_X=$X $([ $C = ncard ] && echo -Wa,--defsym,NCARD=1) -o $T/s.o stub.s
${P}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $F -fno-tree-dominator-opts -fno-ivopts -fno-tree-fre -o $T/c.o stub.c
${P}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,-Ttext=0,--build-id=none,-z,max-page-size=4,--no-warn-rwx-segments -T stub.ld -o $T/stub.elf $T/s.o $T/c.o
${P}objcopy -O binary $T/stub.elf $T/rts_stub.bin
[ $(wc -c < $T/rts_stub.bin) -le 1152 ] || { echo "the stub is too big, see KMemRtsSize"; exit 1; }
F=$(echo "$F" | sed s/-Os/-O2/)
${E}gcc -c -mcpu=arm946e-s -mthumb-interwork -Wa,--defsym,RTS_X=$X -o $T/e.o engine.s
python3 make_font.py > /dev/null
N=; [ $C = ncard ] && N=nand
for f in engine9 pack menu cheats measure fog session $N; do ${E}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/$f.o $f.c; done
${E}gcc -c -mcpu=arm7tdmi -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/e7.o engine7.c
${E}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,--build-id=none,--no-warn-rwx-segments,--no-warn-mismatch -Wl,--defsym=WORK_START=$W -Wl,--defsym=RTS_X=$X -T engine.ld -o $T/engine.elf $T/e.o $T/engine9.o $T/pack.o $T/menu.o $T/cheats.o $T/measure.o $T/fog.o $T/session.o ${N:+$T/nand.o} $T/e7.o
${E}objcopy -O binary $T/engine.elf $T/rts_engine.bin
cp $T/rts_stub.bin $OUT/rts_stub$L.bin; cp $T/rts_engine.bin $C/rts_engine$L.bin; chmod 644 $C/rts_engine$L.bin $OUT/rts_stub$L.bin
[ -n "$KEEP" ] && cp $T/*.elf "$KEEP"/
rm -r $T
ls -l $OUT/rts_stub$L.bin $C/rts_engine$L.bin
