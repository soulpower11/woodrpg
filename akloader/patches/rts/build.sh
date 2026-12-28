#!/bin/sh
# Builds the code of save states for a card into ../../arm9/data/<card>: rts_stub.bin (loader),
# and <card>/rts_engine.bin (menu)
cd "$(dirname "$0")" || exit 1
C=${1:-dstt}; P=arm-none-eabi-; OUT=../../arm9/data/$C; T=$(mktemp -d); mkdir -p $C
# The menu for the EZ-Flash Parallel and EDGE only fits with the compiler of BlocksDS, their files in the repository are made with it
D=$C; [ $C = cyclods ] && D="edge -D_KERNEL_cyclods" # hardware of EDGE, other commands
case $C in ezp|edge|cyclods) P=${WONDERFUL_TOOLCHAIN:-/opt/wonderful}/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-;; esac
P=${CROSS:-$P}; command -v ${P}gcc > /dev/null || { echo "${P}gcc is missing"; exit 1; }
F="-Os -ffreestanding -nostdlib -fomit-frame-pointer -fno-builtin -fno-tree-loop-distribute-patterns -fno-jump-tables -Wall -Wno-unused-function -DCARD_$D"
set -e
W=0x220d000; case $C in ezp|dspico|r4ds|edge|cyclods) W=0x220da00;; esac # see WORK in draw.h
${P}gcc -c -mcpu=arm946e-s -mthumb-interwork -o $T/s.o stub.s
${P}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $F -fno-tree-dominator-opts -fno-ivopts -fno-tree-fre -o $T/c.o stub.c
${P}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,-Ttext=0,--build-id=none,-z,max-page-size=4,--no-warn-rwx-segments -T stub.ld -o $T/stub.elf $T/s.o $T/c.o
${P}objcopy -O binary $T/stub.elf $T/rts_stub.bin
[ $(wc -c < $T/rts_stub.bin) -le 1152 ] || { echo "the stub is too big, see KMemRtsSize"; exit 1; }
F=$(echo "$F" | sed s/-Os/-O2/)
${P}gcc -c -mcpu=arm946e-s -mthumb-interwork -o $T/e.o engine.s
python3 make_font.py > /dev/null
for f in engine9 pack menu cheats measure fog session; do ${P}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/$f.o $f.c; done
${P}gcc -c -mcpu=arm7tdmi -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/e7.o engine7.c
${P}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,--build-id=none,--no-warn-rwx-segments,--no-warn-mismatch -Wl,--defsym=WORK_START=$W -T engine.ld -o $T/engine.elf $T/e.o $T/engine9.o $T/pack.o $T/menu.o $T/cheats.o $T/measure.o $T/fog.o $T/session.o $T/e7.o
${P}objcopy -O binary $T/engine.elf $T/rts_engine.bin
cp $T/rts_stub.bin $OUT/; cp $T/rts_engine.bin $C/; chmod 644 $C/rts_engine.bin $OUT/rts_stub.bin
[ -n "$KEEP" ] && cp $T/*.elf "$KEEP"/
rm -r $T
ls -l $OUT/rts_stub.bin $C/rts_engine.bin
