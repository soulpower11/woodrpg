#!/bin/sh
# Builds Wood. Needs arm-none-eabi-gcc, newlib, ndstool, r4denc, python3, bdftopcf (for the fonts).
# build.sh CARD
#   ace3dsp  Ace3DS+ / R4iLS       _DS_MENU.DAT, _DSMENU.DAT
#   r4       original R4           _DS_MENU.DAT
#   rpg      Acekard R.P.G.        akmenu4.nds
#   r4idsn   R4iDSN                _DSMENU.DAT
# Result: out/CARD with the menu and __rpg, ready for the memory card
set -e
cd "$(dirname "$0")"; P=$PWD; CARD=${1:-ace3dsp}; OUT=out/$CARD
case $CARD in ace3dsp|r4|rpg|r4idsn) ;; *) echo "unknown card: $CARD"; exit 1;; esac
export DEVKITARM=$P/compat DEVKITPRO=$P/compat LIBUNDS=$P/libunds LIBELM=$P/libelm LIBIOACE3DSP=$P/libioace3dsp LIBIOR4=$P/libior4 LIBIORPG=$P/libiorpg LIBIOR4IDSN=$P/libior4idsn STORAGE=$CARD
sh compat/setup.sh
for d in libunds libelm libio$CARD; do make -s -C $d; done
export TARGET=akloader
make -s -C akloader/arm9; make -s -C akloader/arm7
mkdir -p akmenu4/arm9/data/$CARD
for c in arm9 arm7; do cp akloader/$c/$CARD/akloader.$c akmenu4/arm9/data/$CARD/akloader_$c.bin; done
export TARGET=akmenu4
make -s -C akmenu4/arm7; make -s -C akmenu4/arm9
rm -rf $OUT; mkdir -p $OUT
pack() { # name address text
  ndstool -c $OUT/$1.nds -7 akmenu4/arm7/$CARD/akmenu4.arm7 -9 akmenu4/arm9/$CARD/akmenu4.arm9 -r9 $2 -e9 $2 -r7 0x02380000 -e7 0x02380000 -h 0x200 -b akmenu4/akmenu4.bmp "$3" >/dev/null
}
case $CARD in
  ace3dsp)
    for v in "_DS_MENU ACEP" "_DSMENU R4XX"; do set -- $v
      pack $1 0x02000450 "wood;ace3ds+;built from source"
      python3 compat/tools/mkace.py $OUT/$1.nds $2
      r4denc -k 0x4002 $OUT/$1.nds $OUT/$1.dat >/dev/null # it always writes .dat
      mv $OUT/$1.dat $OUT/$1.DAT
    done;;
  r4)
    pack _DS_MENU 0x02000450 "wood r4;built from source"
    r4denc $OUT/_DS_MENU.nds $OUT/_DS_MENU.dat >/dev/null
    mv $OUT/_DS_MENU.dat $OUT/_DS_MENU.DAT;;
  rpg)
    pack akmenu4 0x02000450 "acekard;Real Play Gear;built from source";;
  r4idsn)
    pack _DSMENU 0x02000000 "wood r4idsn;built from source"
    mv $OUT/_DSMENU.nds $OUT/_DSMENU.DAT;;
esac

# folder __rpg, same content as in the makefile of Wood R.P.G. 1.25, with the driver of this card
command -v bdftopcf > /dev/null || { echo "bdftopcf not found (package xfonts-utils or bdftopcf)"; exit 1; }
make -s -C fonts
mkdir -p $OUT/__rpg/fonts $OUT/__rpg/cheats $OUT/__rpg/icons # last two are empty: for usrcheat.dat and own icons
printf '[system]\r\nuiName = gbatemp\r\n' > $OUT/__rpg/globalsettings.ini # same as in the official package
cp fonts/*.pcf $OUT/__rpg/fonts/
cp -r ui language $OUT/__rpg/
case $CARD in
  ace3dsp) env -u TARGET -u STORAGE make -s -C dldi/ace3dsp_sd; cp dldi/ace3dsp_sd/game.dldi $OUT/__rpg/;;
  rpg) DLDI="rpg_sd rpg_nand";;
  *) DLDI=${CARD}_sd;;
esac
for d in $DLDI; do sh compat/dldi.sh $d; cp dldi/$d/$d.dldi $OUT/__rpg/; done
python3 savesize/make_savesize.py $OUT/__rpg/savesize.bin
echo "done: $OUT"
ls -l $OUT
