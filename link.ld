OUTPUT_FORMAT("binary")
ENTRY(start) /* name of entry label */
SECTIONS
{
    . = 0x1000; /* the code should be loaded at 1 KB */

    .text ALIGN (0x1000) : /* align at 4 KB */
    {
        *(.text.start)
        *(.text)
    }

    .rodata ALIGN (0x1000) :
    {
        *(.rodata*)
    }

    .data ALIGN(0x1000) :
    {
        *(.data)
    }

    .bss ALIGN (0x1000) :
    {
        *(COMMON)
        *(.bss)
    }
}
