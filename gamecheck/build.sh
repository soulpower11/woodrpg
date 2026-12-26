#!/bin/sh
# build.sh [out folder]: loader of both cards as WebAssembly, and check.html with it. Needs clang with wasm-ld, and node for check.js
set -e
cd "$(dirname "$0")"; O=${1:-build}; mkdir -p "$O"; L=../akloader/arm9
for c in ace3dsp dstt; do
  d=$O/$c; mkdir -p $d
  for f in $L/data/*.bin $L/data/$c/*.bin; do
    n=$(basename $f .bin)_bin
    printf '#pragma once\nextern "C" unsigned char %s[];\nextern "C" const unsigned int %s_size;\n' $n $n > $d/$n.h
    { printf 'extern "C" {__attribute__((aligned(8))) extern unsigned char %s[];unsigned char %s[]={' $n $n; od -An -v -tu1 $f | tr -s ' \n' ',' | sed 's/^,//'; printf '};extern const unsigned int %s_size;const unsigned int %s_size=%s;}\n' $n $n $(wc -c < $f); } > $d/$n.cpp
  done
  D="-D_STORAGE_r4 -D_STORAGE_ace3dsp -DWOOD162 -DARM9"; [ $c = dstt ] && D="$D -D_STORAGE_dstt"
  o=
  for f in $d/*_bin.cpp $L/source/patches.cpp $L/source/patches_ar.cpp $L/source/patches_cm.cpp $L/source/patches_da.cpp $L/source/patches_dl.cpp $L/source/patches_la.cpp $L/source/patches_ln.cpp $L/source/patches_pr.cpp $L/source/patches_rm.cpp $L/source/patches_sd.cpp $L/source/patches_sr.cpp $L/source/loader.cpp $L/source/encryption.cpp check.cpp; do
    p=$d/$(basename $f .cpp).o
    clang++ --target=wasm32 -O1 -std=c++17 -ffreestanding -fno-exceptions -fno-rtti -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-threadsafe-statics -Wno-narrowing -Wno-everything $D -Ishim -I$d -I$L/source -c $f -o $p
    o="$o $p"
  done
  # memory of the console is below 0xa000000, data of the program is after it
  wasm-ld --no-entry --export=check --import-memory --allow-undefined-file=imports.txt --global-base=167772160 -z stack-size=1048576 --initial-memory=201326592 $o -o $O/$c.wasm
done
node -e '
const fs=require("fs"),[,o]=process.argv,w={};
for(const c of ["ace3dsp","dstt"]) w[c]=fs.readFileSync(o+"/"+c+".wasm").toString("base64");
fs.writeFileSync(o+"/check.html",fs.readFileSync("page.html","utf8").replace("/*CHECK*/",()=>fs.readFileSync("check.js","utf8")).replace("/*WASM*/",()=>JSON.stringify(w)));
' "$O"
