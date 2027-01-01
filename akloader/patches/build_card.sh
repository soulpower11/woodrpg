#!/bin/sh
# Assembles patches for a card into ../arm9/data/<card>. usage: build_card.sh ace3dsp|dstt|ezp|dspico|r4ds|r4-dsl|ak2|edge|cyclods|ncard
cd "$(dirname "$0")" || exit 1
AS=${AS:-arm-none-eabi-as}; OBJCOPY=${OBJCOPY:-arm-none-eabi-objcopy}
C=${1:-ace3dsp}; OUT=../arm9/data/$C; RTS="--defsym RTS=1"; TMP=$(mktemp -d); mkdir -p $OUT
INC="-I include/$C"; case $C in ezp|r4ds) INC="$INC -I include/ace3dsp";; dspico) INC="$INC -I include/ezp -I include/ace3dsp";; ak2|edge|cyclods) INC="$INC -I include/dstt";; esac # the rest is the same
DEF=; [ $C = cyclods ] && { INC="-I include/edge -I include/dstt"; DEF="--defsym CYCLODS=1"; } # hardware of EDGE, other commands
[ $C = r4-dsl ] && { INC="-I include/r4ds -I include/ace3dsp"; DEF="--defsym PLAIN=1"; } # like R4 SDHC, commands are not encrypted
FILES="dma4 sd_save save_nand resetpatch9 patch7wram_sr save_typing bootstub"
[ $C = ncard ] && { FILES="resetpatch9 bootstub"; DEF="--defsym NCARD=1"; } # the other files are in ncard/build.sh or not needed
case $C in cyclods) DEF="$DEF --defsym SAVE_COMPARE=1";; ezp) DEF="$DEF --defsym MULTI=1";; esac # see sd_save.s, multi.s
for f in $FILES; do
  HB=; [ $f = bootstub ] && HB="--defsym HOMEBREW=1"
  $AS -mthumb-interwork -mcpu=arm946e-s --defsym WOOD162=1 $DEF $HB $RTS $INC -I include -o $TMP/$f.elf $f.s || exit 1
  $OBJCOPY -O binary $TMP/$f.elf $OUT/$f.bin || exit 1
done
# place for the reset of games, and the part which it copies, see reset_extra
S=$(wc -c < $OUT/resetpatch9.bin); X=$((0x$(${AS%as}nm $TMP/resetpatch9.elf | awk '$3=="reset_extra"{print $1}')))
[ $S -le 1024 ] && [ $((S-X)) -le $((0x340)) ] || { echo "resetpatch9 is too big: $S, $((S-X))"; exit 1; }
# place for the reset in old homebrew ends there, see patches_hb.cpp
[ $((0x$(${AS%as}nm $TMP/bootstub.elf | awk '$3=="loader"{print $1}'))) -le 960 ] || { echo "bootstub is too big"; exit 1; }
[ $C = ncard ] && { rm -r "$TMP"; exit; }
# size of the program for arm7 is in the code
$AS -mthumb-interwork -mcpu=arm946e-s --defsym HOMEBREW=1 $DEF $INC -I include -o $TMP/hb_reset.elf hb_reset.s && $OBJCOPY -O binary $TMP/hb_reset.elf $OUT/hb_reset.bin || exit 1
if [ $C = ezp ]; then
  $AS -mthumb-interwork -mcpu=arm946e-s --defsym EZP=1 -o $TMP/u.elf unprot_014.s && $OBJCOPY -O binary $TMP/u.elf $OUT/unprot_014.bin || exit 1
  [ $(wc -c < $OUT/unprot_014.bin) -le 128 ] || { echo "unprot_014 is too big"; exit 1; } # KMemProtMeAA to KMemDma
fi
rm -r "$TMP"
