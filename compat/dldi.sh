#!/bin/sh
# Builds a homebrew driver of the 1.25 source: dldi.sh CARD_sd  ->  dldi/CARD_sd/CARD_sd.dldi
set -e
cd "$(dirname "$0")/../dldi/$1"
F="-mcpu=arm7tdmi -mthumb-interwork -fPIC -DARM9 -DDLDI -Os -fomit-frame-pointer -fno-strict-aliasing -ffreestanding -fcommon -ffunction-sections -fdata-sections -w -I../../compat/include -I../../libunds/include -Isource"
rm -rf build; mkdir build; O=
for f in source/*.c source/*.cpp source/*.s; do
  [ -f "$f" ] || continue
  o=build/$(basename "$f").o; O="$O $o"
  case $f in
    *.c) arm-none-eabi-gcc $F -std=gnu99 -fgnu89-inline -c "$f" -o $o;;
    *.cpp) arm-none-eabi-g++ $F -std=gnu++98 -fpermissive -fno-rtti -fno-exceptions -fno-threadsafe-statics -c "$f" -o $o;;
    *.s) arm-none-eabi-gcc $F -x assembler-with-cpp -c "$f" -o $o;;
  esac
done
# header is in .init there
sed 's/KEEP(\*(\.crt0))/KEEP(*(.init))/' ../ace3dsp_sd/dldi.ld > build/dldi.ld
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb-interwork -nostdlib -T build/dldi.ld -Wl,--gc-sections,--no-warn-rwx-segments,-Map,build/map.txt $O -lgcc -o build/$1.elf
arm-none-eabi-objcopy -O binary build/$1.elf $1.dldi
# the size in the header is 2^n. rpg_nand has 20K of variables after it, more than the header says, same as in the official one
python3 - $1.dldi <<'P'
import struct,sys
b=open(sys.argv[1],'rb').read()
start,end=struct.unpack_from('<2I',b,0x40)
assert b[:12]==b'\xed\xa5\x8d\xbf Chishm\0' and end-start==len(b),'header'
assert len(b)<=1<<b[13],'driver is too big'
P
