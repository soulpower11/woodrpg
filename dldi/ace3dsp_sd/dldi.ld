/* Layout of a DLDI driver. The base address can not appear by chance in the code, so the loader can find
   all addresses which it has to change. Names are used by source/dldi_header.s */
OUTPUT_ARCH(arm)
ENTRY(_start)
SECTIONS
{
  . = 0xBF800000;
  .text : { __text_start = .; KEEP(*(.crt0)) *(.text .text.*) __glue_start = .; *(.glue_7 .glue_7t) __glue_end = .; *(.rodata .rodata.*) . = ALIGN(4); }
  .got : { __got_start = .; *(.got.plt) *(.got) __got_end = .; }
  .data : { __data_start = .; *(.data .data.*) . = ALIGN(4); __data_end = .; }
  .bss : { __bss_start = .; *(.bss .bss.*) *(COMMON) . = ALIGN(4); __bss_end = .; }
  __dldi_header_fix_flags = (__bss_end > __bss_start ? 8 : 0) + (__got_end > __got_start ? 4 : 0) + (__glue_end > __glue_start ? 2 : 0);
  __dldi_header_driver_size = LOG2CEIL(__bss_end - __text_start);
  /DISCARD/ : { *(.ARM.exidx* .ARM.extab* .comment .note*) }
}
