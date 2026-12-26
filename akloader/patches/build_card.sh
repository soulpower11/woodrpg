#!/bin/sh
# Assembles patches for a card into ../arm9/data/<card>. usage: build_card.sh ace3dsp|dstt
cd "$(dirname "$0")" || exit 1
AS=${AS:-arm-none-eabi-as}; OBJCOPY=${OBJCOPY:-arm-none-eabi-objcopy}
C=${1:-ace3dsp}; OUT=../arm9/data/$C; RTS="--defsym RTS=1"; TMP=$(mktemp -d); mkdir -p $OUT
for f in dma4 sd_save save_nand resetpatch9 patch7wram_sr save_typing bootstub; do
  $AS -mthumb-interwork -mcpu=arm946e-s --defsym WOOD162=1 $RTS -I include/$C -I include -o $TMP/$f.elf $f.s || exit 1
  $OBJCOPY -O binary $TMP/$f.elf $OUT/$f.bin || exit 1
done
# place for the reset of games, and the part which it copies, see reset_extra
S=$(wc -c < $OUT/resetpatch9.bin); X=$((0x$(${AS%as}nm $TMP/resetpatch9.elf | awk '$3=="reset_extra"{print $1}')))
[ $S -le 1024 ] && [ $((S-X)) -le $((0x340)) ] || { echo "resetpatch9 is too big: $S, $((S-X))"; exit 1; }
# place for the reset in old homebrew ends there, see patches_hb.cpp
[ $((0x$(${AS%as}nm $TMP/bootstub.elf | awk '$3=="loader"{print $1}'))) -le 960 ] || { echo "bootstub is too big"; exit 1; }
# size of the program for arm7 is in the code
$AS -mthumb-interwork -mcpu=arm946e-s -I include/$C -I include -o $TMP/hb_reset.elf hb_reset.s && $OBJCOPY -O binary $TMP/hb_reset.elf $OUT/hb_reset.bin || exit 1
rm -r "$TMP"
