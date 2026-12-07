/* linker.ld - Define cómo GCC debe organizar el archivo del Kernel */
ENTRY(_start) /* Le dice al linker que la primera función a ejecutar se llama _start */

SECTIONS
{
    /* El estándar Multiboot exige que el kernel empiece en 1MB (0x100000) de la RAM */
    . = 0x100000;

    /* Sección de código y cabecera Multiboot */
    .text : ALIGN(4K)
    {
        *(.multiboot)
        *(.text)
    }

    /* Datos de solo lectura */
    .rodata : ALIGN(4K)
    {
        *(.rodata)
    }

    /* Datos inicializados */
    .data : ALIGN(4K)
    {
        *(.data)
    }

    /* Datos no inicializados (y la pila/stack) */
    .bss : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }

    /* Símbolo exportado al Kernel para delimitar el fin de la imagen estática en RAM */
    . = ALIGN(4K);
    _kernel_end = .;
}

