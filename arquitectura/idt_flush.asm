; idt_flush.asm - Rutina para cargar la Interrupt Descriptor Table (IDT)
; Arquitectura: x86 (32-bits)

global idt_flush

section .text
idt_flush:
    ; Recuperar la dirección del puntero IDT desde la pila (parámetro de C)
    mov eax, [esp + 4]
    
    ; Cargar la tabla de interrupciones en la CPU
    lidt [eax]
    
    ; Retorno al flujo de ejecución en C
    ret

section .note.GNU-stack noalloc noexec nowrite progbits

