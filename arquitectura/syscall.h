#ifndef SYSCALL_H
#define SYSCALL_H

#include "../kernel/klibc.h"

/*
 * syscall.h - Despachador de Llamadas al Sistema (Interrupcion software int 0x80).
 * Convencion de registros (estilo Linux x86 32-bits):
 *   EAX = Numero de syscall (codigo de servicio)
 *   EBX = Primer argumento
 *   ECX = Segundo argumento
 *   Retorno devuelto al invocador en EAX.
 */

#define SYS_WRITE   1
#define SYS_GETCHAR 2
#define SYS_UPTIME  3
#define SYS_PS      4
#define SYS_MEMINFO 5
#define SYS_YIELD   6

/* Frame de registros en la pila generado por pushad en syscall_isr_wrapper */
typedef struct {
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp_dummy;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
} registros_syscall_t;

void     syscall_inicializar(void);
uint32_t syscall_handler(registros_syscall_t* regs);
uint32_t syscall_obtener_total_invocaciones(void);

#endif
