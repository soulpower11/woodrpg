#!/bin/sh
# bin2h.sh file.bin out/name_bin -> name_bin.h, name_bin.s
n=$(basename "$2"); s=$(wc -c < "$1" | tr -d ' ')
printf 'extern const unsigned char %s_end[];\nextern const unsigned char %s[];\nextern const unsigned int %s_size;\n' $n $n $n > "$2.h"
printf '.section .rodata.%s,"a"\n.balign 4\n.global %s\n.global %s_size\n.global %s_end\n%s:\n.incbin "%s"\n%s_end:\n.balign 4\n%s_size: .word %s\n' $n $n $n $n $n "$1" $n $n $s > "$2.s"
