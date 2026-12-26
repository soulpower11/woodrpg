SECTIONS
{
  . = 0;
  .text : { *(.head) *(.text .text.*) *(.rodata .rodata.*) }
  .data : { *(.data .data.*) *(.bss .bss.*) *(COMMON) }
  ASSERT(SIZEOF(.data)==0, "the stub can not have variables")
  /DISCARD/ : { *(.ARM.*) *(.comment) *(.note*) }
}
