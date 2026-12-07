#include "syscall.h"
#include "idt.h"
#include "../kernel/pantalla.h"
#include "../kernel/teclado.h"
#include "../kernel/timer.h"
#include "../subsistemas/planificador.h"

extern void syscall_isr_wrapper(void);

static volatile uint32_t total_syscalls = 0;

void syscall_inicializar(void) {
    total_syscalls = 0;
    /* Registrar vector 0x80 (128) en la IDT para llamadas al sistema */
    configurar_puerta_idt(0x80, (uint32_t)syscall_isr_wrapper, 0x08, 0x8E);
}

uint32_t syscall_handler(registros_syscall_t* regs) {
    total_syscalls++;

    switch (regs->eax) {
        case SYS_WRITE: {
            const char* texto = (const char*)regs->ebx;
            if (texto != (const char*)0) {
                pantalla_imprimir(texto);
                return (uint32_t)kstrlen(texto);
            }
            return 0;
        }
        case SYS_GETCHAR:
            return (uint32_t)(unsigned char)teclado_obtener_tecla();

        case SYS_UPTIME:
            return timer_obtener_ticks();

        case SYS_PS:
            listar_procesos();
            return 1;

        case SYS_MEMINFO:
            pantalla_imprimir("[Syscall 0x80] Paginacion x86 activa (CR3/CR0).\n");
            return 1;

        case SYS_YIELD:
            simular_planificacion_round_robin();
            return 1;

        default:
            return 0xFFFFFFFFU;
    }
}

uint32_t syscall_obtener_total_invocaciones(void) {
    return total_syscalls;
}
