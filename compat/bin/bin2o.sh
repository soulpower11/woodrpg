#!/bin/sh
n=$(basename $1 | sed 's/^\([0-9]\)/_\1/; s/[^A-Za-z0-9_]/_/g'); sz=$(stat -c %s $1)
printf 'extern const unsigned char %s_end[];\nextern const unsigned char %s[];\nextern const unsigned int %s_size;\n' $n $n $n > $(basename $1 | tr . _).h
printf '.section .rodata\n.balign 4\n.global %s\n.global %s_size\n.global %s_end\n%s:\n.incbin "%s"\n%s_end:\n.balign 4\n%s_size: .word %s\n' $n $n $n $n $1 $n $n $sz | arm-none-eabi-as -march=armv5te -mthumb-interwork -o $2 -
