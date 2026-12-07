; boot.asm - Punto de entrada del Kernel y cabecera Multiboot
; Arquitectura: x86 (32-bits)
; Sintaxis: Intel

MAGIC       equ 0x1BADB002       ; Número mágico definido por la especificación Multiboot
FLAGS       equ 0x0              ; Banderas (alineación de módulos, memoria, etc.)
CHECKSUM    equ -(MAGIC + FLAGS) ; Suma de comprobación para validar la cabecera

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

section .bss
align 16
stack_bottom:
    resb 16384 ; Reserva de 16 KB para la pila (stack) del Kernel
stack_top:

section .text
global _start
extern kernel_main  ; Símbolo externo definido en kernel.c

_start:
    ; Inicialización del puntero de la pila (Stack Pointer)
    mov esp, stack_top
    
    ; Transferencia de control al código principal en C
    call kernel_main
    
    ; Bucle de seguridad en caso de que kernel_main retorne
    cli
.hang:
    hlt
    jmp .hang

section .note.GNU-stack noalloc noexec nowrite progbits

