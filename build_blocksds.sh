#!/bin/sh
# Usage: ./build_blocksds.sh [card] [loader]   card: ace3dsp (Ace3DS+ / R4iLS, default), gateway (Gateway Blue), r4 (original R4), dstt (r4i-sdhc.com),
#   ttmenu (original DSTT), scfw (SuperCard DSONE SDHC, DSONEi), ezp (EZ-Flash Parallel)
#   dspico (DSpico), ex4ds (EX4DS), edge (EDGE), cyclods (CycloDS Evolution)
#   ak2 (Acekard 2 / 2.1 / 2i), r4ids (r4ids.cn), ak2clone (R4iTT and others with BL2CK OS)
#   amaze3ds (Amaze3DS), edgei (EDGEi), r4dspro (r4dspro.com), r4sdhc (r4sdhc.com, ndslr4.com), r4dsl (r4dsl.net), r4-dsl (r4-dsl.net), n5 (dsn5.com), ncard (N-Card, DSLinker), ncardtest (the same, only reads) or ncarddual (the same, test of big games)
# loader: only the game loader, for other menus such as Pico Launcher (see woodloader/README.md). Result: out-loader-<card>/
# Builds the game loader (arm-none-eabi-gcc, newlib), the menu (BlocksDS) and folder __rpg.
# BLOCKSDS and WONDERFUL_TOOLCHAIN may be set. bdftopcf is needed for the fonts.
# Result: out/ (or out-gateway/, out-r4/, out-dstt/, out-ttmenu/, out-scfw/, out-ezp/, out-dspico/, out-edge/, out-cyclods/, out-ex4ds/, out-ak2/, out-r4ids/, out-ak2clone/, out-amaze3ds/, out-edgei/, out-r4dspro/, out-r4sdhc/, out-r4dsl/, out-r4-dsl/, out-n5/, out-ncard/) with the kernel files and __rpg, ready for the memory card
set -e
cd "$(dirname "$0")"; P=$PWD; CARD=${1:-ace3dsp}; KERNEL= PLAIN=
case $CARD in
  ace3dsp) OUT=out; BUILD=build; FILES="_DS_MENU.DAT _DSMENU.DAT";;
  gateway) OUT=out-gateway; BUILD=build-gateway; FILES=_DSMENU.DAT; CARD=ace3dsp; KERNEL=gateway;; # hardware of Ace3DS+, other header
  r4) OUT=out-r4; BUILD=build-r4; FILES=_DS_MENU.DAT; CARD=r4ds;; # original R4
  r4sdhc) OUT=out-r4sdhc; BUILD=build-r4sdhc; FILES="_DS_MENU.DAT _DS_MENU.INI"; CARD=r4ds; KERNEL=r4sdhc;; # commands of the original R4, kernel is not encrypted
  r4dsl) OUT=out-r4dsl; BUILD=build-r4dsl; FILES="_DS_MENU.DAT _R4__III.DAT"; CARD=r4ds; KERNEL=r4sdhc;; # like r4sdhc, program for the controller is in an own file
  r4-dsl) OUT=out-r4-dsl; BUILD=build-r4-dsl; FILES=_DS_MENU.DAT; CARD=r4ds; KERNEL=r4sdhc; PLAIN=1;; # boot file of r4sdhc, commands are not encrypted
  n5) OUT=out-n5; BUILD=build-n5; FILES="_DS_MENU.DAT _DS_MENU.INI _AX_MENU.DAT"; CARD=r4ds; KERNEL=r4sdhc;; # the same
  dstt) OUT=out-dstt; BUILD=build-dstt; FILES=R4.DAT;;
  ttmenu) OUT=out-ttmenu; BUILD=build-ttmenu; FILES=TTMENU.DAT; CARD=dstt; KERNEL=ttmenu;; # same hardware, other boot file
  scfw) OUT=out-scfw; BUILD=build-scfw; FILES=SCFW.SC; CARD=dstt; KERNEL=scfw;;
  ezp) OUT=out-ezp; BUILD=build-ezp; FILES=EZDS.dat;;
  ex4ds) OUT=out-ex4ds; BUILD=build-ex4ds; FILES=_DS_MENU.DAT; CARD=ace3dsp; KERNEL=ex4ds;; # hardware of Ace3DS+, other key
  ak2) OUT=out-ak2; BUILD=build-ak2; FILES=AKMENU4.NDS; KERNEL=acekard2;;
  r4ids) OUT=out-r4ids; BUILD=build-r4ids; FILES=_DS_MENU.DAT; CARD=ak2; KERNEL=r4ids;; # like ak2, other boot file
  ak2clone) OUT=out-ak2clone; BUILD=build-ak2clone; FILES="_DS_MENU.DAT AKMENU4.NDS"; CARD=ak2; KERNEL=ak2clone;; # like ak2, some start one file and some the other
  amaze3ds) OUT=out-amaze3ds; BUILD=build-amaze3ds; FILES=_DS_MENU.DAT; CARD=ak2; KERNEL=amaze3ds;; # like ak2, other start address
  edgei) OUT=out-edgei; BUILD=build-edgei; FILES=DSEDGEI.DAT; CARD=ak2; KERNEL=edgei;; # like ak2, other boot file
  r4dspro) OUT=out-r4dspro; BUILD=build-r4dspro; FILES=_DS_MENU.DAT; CARD=ak2; KERNEL=r4dspro;; # like ak2, but writes of many sectors break the file system
  ncard) OUT=out-ncard; BUILD=build-ncard; FILES=xmenu.dat;; # N-Card, DSLinker and other clones
  ncardtest) OUT=out-ncard-test; BUILD=build-ncard-test; FILES=xmenu.dat; CARD=ncard; KERNEL=ncardtest;; # only reads, for a first test on a card
  ncarddual) OUT=out-ncard-dual; BUILD=build-ncard-dual; FILES=xmenu.dat; CARD=ncard; KERNEL=ncarddual;; # test of games of more than 256 MB, only writes the tables
  dspico) OUT=out-dspico; BUILD=build-dspico; FILES=_picoboot.nds;;
  edge) OUT=out-edge; BUILD=build-edge; FILES=WOOD.NDS;; # started from the menu of the card
  cyclods) OUT=out-cyclods; BUILD=build-cyclods; FILES=WOOD.NDS; CARD=edge; KERNEL=cyclods;; # CycloDS Evolution: hardware of EDGE, other commands
  *) echo "unknown card: $CARD"; exit 1;;
esac
export DEVKITARM=$P/compat DEVKITPRO=$P/compat LIBUNDS=$P/libunds LIBELM=$P/libelm LIBIOACE3DSP=$P/libioace3dsp LIBIODSTT=$P/libiodstt LIBIOEZP=$P/libioezp LIBIODSPICO=$P/libiodspico LIBIOEDGE=$P/libioedge LIBIONCARD=$P/libioncard LIBIOR4=$P/libior4 LIBIOAK2=$P/libioak2 STORAGE=$CARD KERNEL PLAIN
sh compat/setup.sh
[ $CARD = r4ds ] && IO=r4 || IO=$CARD
# driver is not the same for r4dspro
[ $CARD = ak2 ] && rm -rf libioak2/build libioak2/lib dldi/ak2_sd/build dldi/ak2_sd/game.dldi
# the same for the test of ncard
[ $CARD = ncard ] && rm -rf libioncard/build libioncard/lib dldi/ncard_sd/build dldi/ncard_sd/game.dldi
[ $CARD = edge ] && rm -rf libioedge/build libioedge/lib dldi/edge_sd/build dldi/edge_sd/game.dldi # the same for cyclods
[ $CARD = r4ds ] && rm -rf libior4/build libior4/lib dldi/r4sdhc_sd/build dldi/r4sdhc_sd/game.dldi # the same for r4-dsl
for d in libunds libelm libio$IO; do make -s -C $d; done
# driver for homebrew: a file of it is in __rpg, the loader has its own for a card with a file for other hardware
DRIVER=dldi/${CARD}_sd; [ "$KERNEL" = r4sdhc ] && DRIVER=dldi/r4sdhc_sd # the original R4 has its own
env -u DEVKITARM -u DEVKITPRO -u TARGET -u STORAGE make -s -C $DRIVER
DLDI=${CARD}_sd; [ $CARD = r4ds ] && DLDI=r4_sd; [ "$KERNEL" = r4dspro ] && DLDI=ak2_sd_singlewrite; [ "$KERNEL" = r4sdhc ] && DLDI=r4sdhc_sd; [ "$KERNEL" = cyclods ] && DLDI=cyclods_sd # names are in akloader/arm9/source/main.cpp
cp $DRIVER/game.dldi akloader/arm9/data/$(if [ "$KERNEL" = cyclods ]; then echo cyclods; elif [ -n "$PLAIN" ]; then echo r4-dsl; else echo $CARD; fi)/driver.bin
export TARGET=akloader
# dstt, ttmenu and scfw use the same folders, ace3dsp, gateway and ex4ds too, and the loader for other menus
rm -rf akloader/arm9/$CARD akloader/arm7/$CARD
if [ "$2" = loader ]; then
  KEY= # the reset reads files as the card starts them: encrypted on some, the keys are in blocksds/Makefile
  case $CARD-$KERNEL in ace3dsp-|ace3dsp-gateway) KEY=0x4002;; ace3dsp-ex4ds|r4ds-) KEY=0x484a;; esac
  export PICO=1 PICO_VERSION=$(cat woodloader/version.txt); [ $OUT = out ] && OUT=out-loader-ace3dsp || OUT=out-loader-${OUT#out-}
else
  unset PICO
fi
make -s -C akloader/arm9; make -s -C akloader/arm7
if [ "$2" = loader ]; then
  rm -rf $OUT/__rpg; mkdir -p $OUT/__rpg
  sh woodloader/build.sh akloader/arm9/$CARD/akloader.arm9 akloader/arm7/$CARD/akloader.arm7 $OUT/__rpg $KEY
  sh woodloader/states/build.sh $P/$OUT/__rpg
  cp $DRIVER/game.dldi $OUT/__rpg/$DLDI.dldi
  python3 savesize/make_savesize.py $OUT/__rpg/savesize.bin
  rm -rf akloader/arm9/$CARD akloader/arm7/$CARD # not for the menu
  echo "done: $OUT/"; exit 0
fi
env -u DEVKITARM -u DEVKITPRO -u TARGET make -C blocksds B=$BUILD

# folder __rpg, same content as in the makefile of Wood R.P.G. 1.25, with the driver of this card
command -v bdftopcf > /dev/null || { echo "bdftopcf not found (package xfonts-utils or bdftopcf)"; exit 1; }
make -s -C fonts
rm -rf $OUT/__rpg
mkdir -p $OUT/__rpg/fonts $OUT/__rpg/cheats $OUT/__rpg/icons # last two are empty: for usrcheat.dat and own icons
for f in $FILES; do cp blocksds/$BUILD/$f $OUT/; done
for f in $FILES; do case $f in _DS_MENU.INI|_AX_MENU.DAT|_R4__III.DAT) ;; *) python3 blocksds/label.py $OUT/$f ${KERNEL:-$CARD};; esac; done # Wood finds itself by it
cp fonts/*.pcf $OUT/__rpg/fonts/
cp -r ui language $OUT/__rpg/
cp $DRIVER/game.dldi $OUT/__rpg/$DLDI.dldi
python3 savesize/make_savesize.py $OUT/__rpg/savesize.bin
echo "done: $OUT/"
