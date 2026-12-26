#!/bin/sh
# Builds the startup files. Needs: arm-none-eabi-gcc + newlib, ndstool, r4denc on PATH.
cd "$(dirname "$0")" || exit 1
mkdir -p lib
F="-mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -Os -fcommon -isystem include -w"
arm-none-eabi-gcc $F -c src/sysbase.c -o lib/sysbase.o &&
arm-none-eabi-g++ $F -fno-exceptions -fno-rtti -std=gnu++98 -DARM9 -I../libunds/include -c src/cxxsmall.cpp -o lib/cxxsmall.o &&
arm-none-eabi-gcc $F -c src/build_argv.c -o lib/build_argv.o &&
arm-none-eabi-gcc -marm -mthumb-interwork -march=armv5te -c src/ds_arm9_crt0.s -o lib/ds_arm9_crt0.o
