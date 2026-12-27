#!/bin/sh
# Builds the code of save states for a card into ../../arm9/data/<card>: rts_stub.bin (loader),
# and <card>/rts_engine.bin (menu)
cd "$(dirname "$0")" || exit 1
P=${CROSS:-arm-none-eabi-}; C=${1:-dstt}; OUT=../../arm9/data/$C; T=$(mktemp -d); mkdir -p $C
F="-Os -ffreestanding -nostdlib -fomit-frame-pointer -fno-builtin -fno-tree-loop-distribute-patterns -fno-jump-tables -Wall -Wno-unused-function -DCARD_$C"
set -e
W=0x220d000; case $C in ezp|dspico|r4ds) W=0x220da00;; esac # see WORK in draw.h
${P}gcc -c -mcpu=arm946e-s -mthumb-interwork -o $T/s.o stub.s
${P}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $F -fno-tree-dominator-opts -fno-ivopts -fno-tree-fre -o $T/c.o stub.c
${P}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,-Ttext=0,--build-id=none,-z,max-page-size=4,--no-warn-rwx-segments -T stub.ld -o $T/stub.elf $T/s.o $T/c.o
${P}objcopy -O binary $T/stub.elf $OUT/rts_stub.bin
[ $(wc -c < $OUT/rts_stub.bin) -le 1152 ] || { echo "the stub is too big, see KMemRtsSize"; exit 1; }
F=$(echo "$F" | sed s/-Os/-O2/)
${P}gcc -c -mcpu=arm946e-s -mthumb-interwork -o $T/e.o engine.s
python3 make_font.py > /dev/null
for f in engine9 pack menu cheats measure fog session; do ${P}gcc -c -mcpu=arm946e-s -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/$f.o $f.c; done
${P}gcc -c -mcpu=arm7tdmi -mthumb -mthumb-interwork $(echo "$F" | sed s/-O2/-Os/) -o $T/e7.o engine7.c
${P}gcc -nostdlib -mcpu=arm946e-s -Wl,--use-blx,--build-id=none,--no-warn-rwx-segments,--no-warn-mismatch -Wl,--defsym=WORK_START=$W -T engine.ld -o $T/engine.elf $T/e.o $T/engine9.o $T/pack.o $T/menu.o $T/cheats.o $T/measure.o $T/fog.o $T/session.o $T/e7.o
${P}objcopy -O binary $T/engine.elf $C/rts_engine.bin; chmod 644 $C/rts_engine.bin $OUT/rts_stub.bin
[ -n "$KEEP" ] && cp $T/*.elf "$KEEP"/
rm -r $T
ls -l $OUT/rts_stub.bin $C/rts_engine.bin
