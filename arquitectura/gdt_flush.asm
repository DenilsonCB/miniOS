; gdt_flush.asm - Rutina para cargar la Global Descriptor Table (GDT)
; Arquitectura: x86 (32-bits)

global gdt_flush

section .text
gdt_flush:
    ; Recuperar la dirección del puntero GDT desde la pila (parámetro de C)
    mov eax, [esp + 4]
    
    ; Cargar la GDT utilizando la instrucción lgdt
    lgdt [eax]

    ; Actualizar los registros de segmento de datos
    ; 0x10 representa el desplazamiento del segmento de datos en la GDT (Descriptor 2)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Realizar un salto lejano (far jump) para recargar el registro CS (Code Segment)
    ; 0x08 representa el desplazamiento del segmento de código en la GDT (Descriptor 1)
    jmp 0x08:flush_cs

flush_cs:
    ; Retorno al código C con los nuevos segmentos aplicados
    ret

section .note.GNU-stack noalloc noexec nowrite progbits

