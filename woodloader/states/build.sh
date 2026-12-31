#!/bin/sh
# Usage: woodloader/states/build.sh folder : makes woodStates.bin. Called by build_blocksds.sh, the libraries and STORAGE, KERNEL are from there
set -e
D=$(cd "$(dirname "$0")" && pwd); P=$(cd "$D/../.." && pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
R=$P/akloader/patches/rts; ENGINE=$R/$STORAGE/rts_engine.bin
[ "$KERNEL" = cyclods ] && ENGINE=$R/cyclods/rts_engine.bin
[ -n "$PLAIN" ] && ENGINE=$R/r4-dsl/rts_engine.bin
[ -f "$ENGINE" ] || exit 0 # no save states for this card
IO=$STORAGE; [ $IO = r4ds ] && IO=r4
M=$P/akmenu4; S=$M/arm9/source
python3 "$P/blocksds/lz.py" "$ENGINE" "$T/engine.lz"; sh "$P/blocksds/bin2h.sh" "$T/engine.lz" "$T/rts_engine_bin"
F="-mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -Os -fomit-frame-pointer -ffunction-sections -fdata-sections -fno-strict-aliasing -w -DARM9 -D_STORAGE_r4 -D_STORAGE_ace3dsp -D_STORAGE_$STORAGE ${KERNEL:+-D_KERNEL_$KERNEL} ${PLAIN:+-DCARD_PLAIN}
 -isystem $P/compat/include -I$D -I$T -I$S -I$S/ui -I$S/font -I$M/share -I$P/libunds/include -I$P/libelm/include -I$P/libio$IO/include -include $D/menu.h"
for f in "$D/states.cpp" "$S/statefile.cpp" "$S/cheatundo.cpp" "$S/inifile.cpp" "$S/bmp15.cpp" "$S/ui/uisettings.cpp" "$S/font/font.cpp" "$S/font/font_pcf.cpp" "$S/font/fontfactory.cpp" "$S/crtsmall.cpp" "$M/share/stringtool.cpp"; do
  case $f in */crtsmall.cpp) V=98;; *) V=17;; esac
  arm-none-eabi-g++ -std=gnu++$V -fpermissive -fno-exceptions -fno-rtti -fno-threadsafe-statics $F -c "$f" -o "$T/$(basename "$f" .cpp).o" &
  O="$O $T/$(basename "$f" .cpp).o"
done
wait
arm-none-eabi-as -march=armv5te "$T/rts_engine_bin.s" -o "$T/engine.o"; arm-none-eabi-as "$D/start.s" -o "$T/start.o"
arm-none-eabi-g++ -mthumb -mthumb-interwork -march=armv5te -nostartfiles -T "$D/states.ld" -Wl,--gc-sections -o "$T/elf" "$T/start.o" $O "$T/engine.o" "$P/compat/lib/sysbase.o" "$P/compat/lib/cxxsmall.o" \
  -L"$P/libelm/lib" -L"$P/libio$IO/lib" -L"$P/libunds/lib" -Wl,--start-group -lelm -lio$IO -lunds9 -lc -lgcc -lstdc++ -Wl,--end-group
arm-none-eabi-objcopy -O binary "$T/elf" "$1/woodStates.bin"
[ -z "$STATES_ELF" ] || cp "$T/elf" "$STATES_ELF"
