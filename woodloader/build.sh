#!/bin/sh
# Usage: woodloader/build.sh loader9.bin loader7.bin folder [key] : makes woodloader9.bin, woodloader7.bin and woodReturn.bin. Called by build_blocksds.sh
set -e
D=$(cd "$(dirname "$0")" && pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
python3 "$D/../blocksds/lz.py" "$1" "$T/loader9.lz"; cp "$2" "$T/loader7.bin"; printf '\0Wood Loader %s\0' "$(cat "$D/version.txt")" > "$T/version"; mkdir -p "$3"
link() { # source address result
  arm-none-eabi-as -I "$T" -o "$T/o" "$D/$1.s"
  arm-none-eabi-ld -Ttext $2 -o "$T/elf" "$T/o"
  arm-none-eabi-objcopy -O binary "$T/elf" "$3"
}
link start9 0x06800000 "$3/woodloader9.bin"
link start7 0x06000000 "$3/woodloader7.bin"
link return9 0x02000000 "$T/return9.bin"
[ $(wc -c < "$3/woodloader9.bin") -le 131072 ] || { echo "woodloader9.bin is too big for VRAM A"; exit 1; }
python3 "$D/make_return.py" "$T/return9.bin" "$2" "$3/woodReturn.bin"
[ -z "$4" ] || { python3 "$D/../blocksds/r4denc.py" -k $4 "$3/woodReturn.bin" "$T/return" > /dev/null; cp "$T/return" "$3/woodReturn.bin"; }
