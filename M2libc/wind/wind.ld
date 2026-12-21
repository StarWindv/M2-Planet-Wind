ENTRY(_start)
SECTIONS {
  .text 0x8000 : { *(.text) }
  .data 0x02000000 : { *(.data) }
  .bss  0x03000000 : { *(.bss) }
}
