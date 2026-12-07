; isr.asm - Wrappers en ensamblador para Excepciones CPU e IRQs (x86 32-bits)

global isr0_wrapper
global isr13_wrapper
global isr14_wrapper
global irq0_timer_wrapper
global teclado_isr_wrapper
global syscall_isr_wrapper

extern isr_excepcion_handler
extern timer_handler
extern teclado_handler
extern syscall_handler

section .text

; Excepcion 0 (#DE - Division por cero): la CPU no empuja codigo de error
isr0_wrapper:
    cli
    push dword 0        ; codigo de error ficticio para alinear frame
    push dword 0        ; numero de interrupcion
    jmp isr_excepcion_comun

; Excepcion 13 (#GP - General Protection Fault): la CPU ya empujo cod_error
isr13_wrapper:
    cli
    push dword 13
    jmp isr_excepcion_comun

; Excepcion 14 (#PF - Page Fault): la CPU ya empujo cod_error y cargo CR2
isr14_wrapper:
    cli
    push dword 14
    jmp isr_excepcion_comun

isr_excepcion_comun:
    pushad
    push esp            ; puntero a registros_isr_t en la pila
    call isr_excepcion_handler
    add esp, 4
    popad
    add esp, 8          ; descartar num_int y cod_error
    iretd

; IRQ0 (Vector 32): Temporizador hardware PIT 8253/8254
irq0_timer_wrapper:
    pushad
    call timer_handler
    popad
    iretd

; IRQ1 (Vector 33): Controlador de teclado PS/2
teclado_isr_wrapper:
    pushad
    call teclado_handler
    popad
    iretd

; Interrupcion de software 0x80 (Vector 128): Llamadas al sistema (Syscalls)
syscall_isr_wrapper:
    pushad
    push esp                ; puntero a registros_syscall_t en la pila
    call syscall_handler
    add esp, 4
    mov [esp + 28], eax     ; preservar retorno EAX dentro del frame de pushad
    popad
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits
