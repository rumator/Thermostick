ENTRY(probe_reset)
MEMORY { SRAM (rwx) : ORIGIN = 0x20000000, LENGTH = 20K }
SECTIONS {
 .vectors : { KEEP(*(.vectors)) } > SRAM
 .text : { *(.text*) *(.rodata*) } > SRAM
 .data 0x20002800 : { *(.data*) } > SRAM
 .bss 0x20002c00 (NOLOAD) : { *(.bss*) *(COMMON) } > SRAM
 ASSERT(. <= 0x20003000, "Probe overlaps log")
 .history 0x20003000 (NOLOAD) : { KEEP(*(.history)) } > SRAM
 ASSERT(. <= 0x20004000, "Log overlaps stack")
 .report 0x20004f00 (NOLOAD) : { KEEP(*(.report)) } > SRAM
 /DISCARD/ : { *(.comment*) *(.ARM.exidx*) *(.ARM.extab*) }
}
