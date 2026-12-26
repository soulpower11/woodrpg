#!/bin/sh
# Builds the game loader (arm-none-eabi-gcc, newlib) and then the menu (BlocksDS) for Ace3DS+ / R4iLS.
# BLOCKSDS and WONDERFUL_TOOLCHAIN may be set. bdftopcf is needed for the fonts.
# Result: out/ with _DS_MENU.DAT, _DSMENU.DAT and __rpg, ready for the memory card
set -e
cd "$(dirname "$0")"; P=$PWD
export DEVKITARM=$P/compat DEVKITPRO=$P/compat LIBUNDS=$P/libunds LIBELM=$P/libelm LIBIOACE3DSP=$P/libioace3dsp STORAGE=ace3dsp
sh compat/setup.sh
for d in libunds libelm libioace3dsp; do make -s -C $d; done
export TARGET=akloader
make -s -C akloader/arm9; make -s -C akloader/arm7
env -u DEVKITARM -u DEVKITPRO -u TARGET -u STORAGE make -C blocksds

# folder __rpg, same content as in the makefile of Wood R.P.G. 1.25, with the driver of this card
command -v bdftopcf > /dev/null || { echo "bdftopcf not found (package xfonts-utils or bdftopcf)"; exit 1; }
make -s -C fonts
env -u DEVKITARM -u DEVKITPRO -u TARGET -u STORAGE make -s -C dldi/ace3dsp_sd
rm -rf out/__rpg
mkdir -p out/__rpg/fonts out/__rpg/cheats out/__rpg/icons # last two are empty: for usrcheat.dat and own icons
printf '[system]\r\nuiName = gbatemp\r\n' > out/__rpg/globalsettings.ini # same as in the official package
cp blocksds/build/_DS_MENU.DAT blocksds/build/_DSMENU.DAT out/
cp fonts/*.pcf out/__rpg/fonts/
cp -r ui language out/__rpg/
cp dldi/ace3dsp_sd/game.dldi out/__rpg/
python3 savesize/make_savesize.py out/__rpg/savesize.bin
echo "done: out/"
