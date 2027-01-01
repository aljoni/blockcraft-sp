ENTRY(_start)
MEMORY {
  ROM (rx) : ORIGIN = 0x08000000, LENGTH = 32M
  FAST (rwx) : ORIGIN = 0x03000000, LENGTH = 26K
  WORK (rw) : ORIGIN = 0x02000000, LENGTH = 256K
}
SECTIONS {
  .text : { KEEP(*(.boot)) KEEP(*(.marker)) *(.text*) *(.rodata*) . = ALIGN(4); } >ROM
  .iwram : {
    __hot = .; *(.iwram*) *(.data*) . = ALIGN(4); __endhot = .;
  } >FAST AT>ROM
  __rom_hot = LOADADDR(.iwram);
  __mod_bank = ORIGIN(ROM) + 0x60000;
  ASSERT(__rom_hot + SIZEOF(.iwram) <= __mod_bank - 48, "engine overlaps mod bank seal")
  .bss (NOLOAD) : { __bss = .; KEEP(*(.bss.meter)) *(.bss*) *(COMMON) . = ALIGN(4); __endbss = .; } >WORK
  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*) }
}
