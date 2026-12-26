#!/bin/sh
# Builds Wood for the Ace3DS+ / R4iLS. Needs arm-none-eabi-gcc, newlib, ndstool, r4denc, python3, bdftopcf (for the fonts).
# Result: out/ with _DS_MENU.DAT, _DSMENU.DAT and __rpg, ready for the memory card
set -e
cd "$(dirname "$0")"; P=$PWD
export DEVKITARM=$P/compat DEVKITPRO=$P/compat LIBUNDS=$P/libunds LIBELM=$P/libelm LIBIOACE3DSP=$P/libioace3dsp STORAGE=ace3dsp
sh compat/setup.sh
for d in libunds libelm libioace3dsp; do make -s -C $d; done
export TARGET=akloader
make -s -C akloader/arm9; make -s -C akloader/arm7
mkdir -p akmenu4/arm9/data/ace3dsp
for c in arm9 arm7; do cp akloader/$c/ace3dsp/akloader.$c akmenu4/arm9/data/ace3dsp/akloader_$c.bin; done
export TARGET=akmenu4
make -s -C akmenu4/arm7; make -s -C akmenu4/arm9
A=akmenu4/arm9/ace3dsp/akmenu4.arm9; B=akmenu4/arm7/ace3dsp/akmenu4.arm7
mkdir -p out
for v in "_DS_MENU ACEP" "_DSMENU R4XX"; do set -- $v
  ndstool -c out/$1.nds -7 $B -9 $A -r9 0x02000450 -e9 0x02000450 -r7 0x02380000 -e7 0x02380000 -h 0x200 -b akmenu4/akmenu4.bmp "wood;ace3ds+;built from source" >/dev/null
  python3 compat/tools/mkace.py out/$1.nds $2
  r4denc -k 0x4002 out/$1.nds out/$1.dat >/dev/null
  mv out/$1.dat out/$1.DAT
done

# folder __rpg, same content as in the makefile of Wood R.P.G. 1.25, with the driver of this card
command -v bdftopcf > /dev/null || { echo "bdftopcf not found (package xfonts-utils or bdftopcf)"; exit 1; }
make -s -C fonts
env -u TARGET -u STORAGE make -s -C dldi/ace3dsp_sd
rm -rf out/__rpg
mkdir -p out/__rpg/fonts out/__rpg/cheats out/__rpg/icons # last two are empty: for usrcheat.dat and own icons
printf '[system]\r\nuiName = gbatemp\r\n' > out/__rpg/globalsettings.ini # same as in the official package
cp fonts/*.pcf out/__rpg/fonts/
cp -r ui language out/__rpg/
cp dldi/ace3dsp_sd/game.dldi out/__rpg/
python3 savesize/make_savesize.py out/__rpg/savesize.bin
echo "done: out/"
ls -l out
