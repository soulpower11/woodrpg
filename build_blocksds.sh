#!/bin/sh
# Usage: ./build_blocksds.sh [card]   card: ace3dsp (Ace3DS+ / R4iLS, default) or dstt (r4i-sdhc.com)
# Builds the game loader (arm-none-eabi-gcc, newlib), the menu (BlocksDS) and folder __rpg.
# BLOCKSDS and WONDERFUL_TOOLCHAIN may be set. bdftopcf is needed for the fonts.
# Result: out/ (or out-dstt/) with the kernel files and __rpg, ready for the memory card
set -e
cd "$(dirname "$0")"; P=$PWD; CARD=${1:-ace3dsp}
case $CARD in
  ace3dsp) OUT=out; BUILD=build; FILES="_DS_MENU.DAT _DSMENU.DAT";;
  dstt) OUT=out-dstt; BUILD=build-dstt; FILES=R4.DAT;;
  *) echo "unknown card: $CARD"; exit 1;;
esac
export DEVKITARM=$P/compat DEVKITPRO=$P/compat LIBUNDS=$P/libunds LIBELM=$P/libelm LIBIOACE3DSP=$P/libioace3dsp LIBIODSTT=$P/libiodstt STORAGE=$CARD
sh compat/setup.sh
for d in libunds libelm libio$CARD; do make -s -C $d; done
# driver for homebrew: a file of it is in __rpg, the loader has its own for a card with a file for other hardware
env -u DEVKITARM -u DEVKITPRO -u TARGET -u STORAGE make -s -C dldi/${CARD}_sd
cp dldi/${CARD}_sd/game.dldi akloader/arm9/data/$CARD/driver.bin
export TARGET=akloader
make -s -C akloader/arm9; make -s -C akloader/arm7
env -u DEVKITARM -u DEVKITPRO -u TARGET make -C blocksds B=$BUILD

# folder __rpg, same content as in the makefile of Wood R.P.G. 1.25, with the driver of this card
command -v bdftopcf > /dev/null || { echo "bdftopcf not found (package xfonts-utils or bdftopcf)"; exit 1; }
make -s -C fonts
rm -rf $OUT/__rpg
mkdir -p $OUT/__rpg/fonts $OUT/__rpg/cheats $OUT/__rpg/icons # last two are empty: for usrcheat.dat and own icons
printf '[system]\r\nuiName = gbatemp\r\n' > $OUT/__rpg/globalsettings.ini # same as in the official package
for f in $FILES; do cp blocksds/$BUILD/$f $OUT/; done
cp fonts/*.pcf $OUT/__rpg/fonts/
cp -r ui language $OUT/__rpg/
cp dldi/${CARD}_sd/game.dldi $OUT/__rpg/
python3 savesize/make_savesize.py $OUT/__rpg/savesize.bin
echo "done: $OUT/"
