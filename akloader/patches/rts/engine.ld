SECTIONS
{
  . = 0x2200000;
  .text : { *(.head) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.*) . = ALIGN(4); }
  ASSERT(SIZEOF(.text)<=95*512, "the engine is too big for its place in the file")
  .bss (NOLOAD) : { bssStart = .; *(.bss .bss.*) *(COMMON) . = ALIGN(4); bssEnd = .; }
  ASSERT(.<=WORK_START, "no memory for the buffer")
  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }
}
