ENTRY(sqgui_demo)
PHDRS { image PT_LOAD FILEHDR PHDRS FLAGS(7); }
SECTIONS {
    . = 0x30000 + SIZEOF_HEADERS;
    .text : { *(.text .text.*) } :image
    .rodata : { *(.rodata .rodata.*) } :image
    .data : { *(.data .data.*) } :image
    .bss : { *(.bss .bss.* COMMON) } :image
}
