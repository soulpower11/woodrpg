#!/bin/sh
# Assembles the code that goes into games into ../arm9/data/CARD
# build_card.sh CARD     card: ace3dsp, r4, rpg, r4idsn, ak2i
cd "$(dirname "$0")" || exit 1
CARD=$1; [ -d "include/$CARD" ] && [ -f "include/$CARD/sd_read.s" ] || { echo "unknown card: $CARD"; exit 1; }
AS=${AS:-arm-none-eabi-as}; OBJCOPY=${OBJCOPY:-arm-none-eabi-objcopy}; NM=${AS%as}nm
OUT=../arm9/data/$CARD; TMP=$(mktemp -d); trap 'rm -r "$TMP"' EXIT; mkdir -p $OUT
FILES="dma4 sd_save save_nand resetpatch9 patch7wram_sr save_typing"; HB="--defsym WOOD162=1"
if [ $CARD = ace3dsp ]; then
  FILES="$FILES bootstub"
  HB= # reset in homebrew is in bootstub.s
else
  OPT="--defsym SAVE_SIZE=1"
fi
for f in $FILES hb_reset; do
  DEF="--defsym WOOD162=1"; [ $f = hb_reset ] && DEF=$HB
  $AS -mthumb-interwork -mcpu=arm946e-s $DEF --defsym CARD_$CARD=1 $OPT -I include/$CARD -I include -o $TMP/$f.elf $f.s || exit 1
  $OBJCOPY -O binary $TMP/$f.elf $OUT/$f.bin || exit 1
done
size() { wc -c < $OUT/$1.bin; }
sym() { echo $((0x$($NM $TMP/$1.elf | awk -v s=$2 '$3==s{print $1}'))); }
# place for the reset of games, and the part which it copies, see reset_extra
[ $(size resetpatch9) -le 1024 ] && [ $(($(size resetpatch9)-$(sym resetpatch9 reset_extra))) -le $((0x340)) ] || { echo "resetpatch9 is too big: $(size resetpatch9)"; exit 1; }
# code for dma is after it in Pokemon Typing DS
[ $(size save_typing) -le 1024 ] || { echo "save_typing is too big: $(size save_typing)"; exit 1; }
# 0x23ff900 - 0x23ffc00
[ $(size hb_reset) -le 768 ] || { echo "hb_reset is too big: $(size hb_reset)"; exit 1; }
# place for the reset in old homebrew ends there, see patches_hb.cpp
[ $CARD != ace3dsp ] || [ $(sym bootstub loader) -le 960 ] || { echo "bootstub is too big"; exit 1; }
