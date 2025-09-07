ENTRY(_start)
OUTPUT_FORMAT(binary)

SECTIONS
{
    . = 0x1000;
    
    .text ALIGN(4) : {
        *(.text)
    }
    
    .rodata ALIGN(4) : {
        *(.rodata)
        *(.rodata.*)
    }
    
    .data ALIGN(4) : {
        *(.data)
        *(.data.*)
    }
    
    .bss ALIGN(4) : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }
}