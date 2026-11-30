/* Flat binary linked at the 1ST_READ.BIN load address (no KOS, no libc). */
ENTRY(start)
SECTIONS
{
  . = 0x8c010000;
  .text   : { *crt0.o(.text) *(.text .text.*) }
  .rodata : { *(.rodata .rodata.*) }
  .data   : { *(.data .data.*) . = ALIGN(4); }
  /* End of the loaded image: an appended exit payload starts here (exit.c) */
  _image_end = .;
  __bss_start = .;
  .bss    : { *(.bss .bss.* COMMON) }
  . = ALIGN(4);
  _end = .;
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
