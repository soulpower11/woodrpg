/* woodStates.bin: everything in the main memory, before the loader. See states.h */
OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)
SECTIONS
{
	. = 0x02000000;
	.text : { KEEP(*(.start)) *(.text .text.* .gnu.linkonce.t.* .glue_7 .glue_7t .itcm .itcm.*) }
	.rodata : { *(.rodata .rodata.* .gnu.linkonce.r.*) }
	.ARM.extab : { *(.ARM.extab*) }
	.ARM.exidx : { *(.ARM.exidx*) }
	.init_array : { . = ALIGN(4); __init_array_start = .; KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array)) KEEP(*(.ctors)) __init_array_end = .; }
	.data : { *(.data .data.* .dtcm .dtcm.* .ewram) . = ALIGN(4); }
	.bss : { __bss_start = .; *(.bss .bss.* .sbss .sbss.* COMMON) . = ALIGN(32); __bss_end = .; }
	__end__ = .;
	__heap_end = 0x023a0000;
	__stack = 0x023b0000;
	/DISCARD/ : { *(.comment) *(.eh_frame*) }
}
