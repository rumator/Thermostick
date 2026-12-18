ENTRY(probe_reset)
MEMORY {
 FLASH (rx) : ORIGIN = 0x08003000, LENGTH = 0x2e80
 SRAM (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
SECTIONS {
 .vectors : { KEEP(*(.vectors)) } > FLASH
 .text : { *(.text*) *(.rodata*) } > FLASH
 .data : { *(.data*) } > SRAM AT>FLASH
 ASSERT(SIZEOF(.data)==0,"Nonzero initialized RAM needs startup copy")
 .bss (NOLOAD) : { __zero_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __zero_end = .; } > SRAM
 ASSERT(. <= 0x20004100,"Insufficient stack")
 .report 0x20004f00 (NOLOAD) : { KEEP(*(.report)) } > SRAM
 /DISCARD/ : { *(.comment*) *(.ARM.exidx*) *(.ARM.extab*) }
}
