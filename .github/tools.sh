#!/bin/sh
# Builds ndstool and r4denc from source. usage: tools.sh folder, the programs are in folder/bin then
set -e
D=${1:?folder}; mkdir -p "$D/bin"; cd "$D"
get(){ # name commit
  mkdir "$1"; git -C "$1" init -q
  git -C "$1" fetch -q --depth 1 "https://github.com/devkitPro/$1" "$2"
  git -C "$1" checkout -q FETCH_HEAD
}
get ndstool 76e8b681bb225d945a48852821e03114e6c7ce1c
get dstools 807da5d15033790f9cd15b7cc1172a79cb5ac4bc
for f in ndstool/source/*.c; do gcc -O2 -w -DPACKAGE_VERSION='"source"' -c "$f" -o "$f.o"; done
g++ -O2 -w -DPACKAGE_VERSION='"source"' -o bin/ndstool ndstool/source/*.cpp ndstool/source/*.c.o
g++ -O2 -w -o bin/r4denc dstools/src/r4denc/r4denc.cpp
