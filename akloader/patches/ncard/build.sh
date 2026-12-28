#!/bin/sh
# Code for saves of 4 Mbit on N-Card, into ../../arm9/data/ncard. P: name of the toolchain up to the last -, OUT: other folder
cd "$(dirname "$0")" || exit 1
P=${P:-arm-none-eabi-}; OUT=${OUT:-../../arm9/data/ncard}; TMP=$(mktemp -d); mkdir -p $OUT
F="-mcpu=arm7tdmi -mthumb -mthumb-interwork -ffreestanding -nostdlib -Wall -Wextra -ffixed-r9 -fno-jump-tables -fno-tree-loop-distribute-patterns -Wl,-Ttext=0,-e,_start,-z,noexecstack -I$TMP"
${P}gcc $F ${FAST:--Os} -o $TMP/sd_save.elf sd_save.s fast.c && ${P}objcopy -O binary $TMP/sd_save.elf $OUT/sd_save.bin || exit 1
${P}nm $TMP/sd_save.elf | awk '$2=="T"{print ".equ p_"$3", 0x"$1}' > $TMP/fast.inc
${P}gcc $F -Os $D -Wa,-I$TMP -o $TMP/bank.elf start.s bank.c && ${P}objcopy -O binary $TMP/bank.elf $OUT/ncard_bank.bin || exit 1
[ $(wc -c < $OUT/sd_save.bin) -le 892 ] || { echo "sd_save is too big: $(wc -c < $OUT/sd_save.bin)"; exit 1; } # as for Ace3DS+
[ $(wc -c < $OUT/ncard_bank.bin) -le 2048 ] || { echo "ncard_bank is too big"; exit 1; }
rm -r "$TMP"
