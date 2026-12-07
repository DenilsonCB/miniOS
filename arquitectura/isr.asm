; isr.asm - Wrappers en ensamblador para las Rutinas de Servicio de Interrupción (ISRs)
; Arquitectura: x86 (32-bits)

global teclado_isr_wrapper
extern teclado_handler

section .text
teclado_isr_wrapper:
    ; Guardar el estado actual de los registros (Preservación del contexto)
    pushad
    
    ; Llamar al controlador principal escrito en C
    call teclado_handler
    
    ; Restaurar el estado previo de los registros
    popad
    
    ; Retorno de la interrupción (Interrupt Return - restaura EIP, CS, y EFLAGS)
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits

