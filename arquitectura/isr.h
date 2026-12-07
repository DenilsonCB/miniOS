#ifndef ISR_H
#define ISR_H

#include "../kernel/klibc.h"

/*
 * isr.h - Estructuras y manejadores de Rutinas de Servicio de Interrupcion (ISR).
 * El orden de campos de registros_isr_t refleja exactamente la pila x86 tras:
 *   1) CPU empuja EFLAGS, CS, EIP (y cod_error en excepciones 8, 10-14, 17).
 *   2) Wrapper en isr.asm empuja num_int (y cod_error=0 si la CPU no lo empujo).
 *   3) Wrapper ejecuta pushad (EAX, ECX, EDX, EBX, ESP_orig, EBP, ESI, EDI).
 */
typedef struct {
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp_dummy;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
    uint32_t num_int;
    uint32_t cod_error;
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
} registros_isr_t;

/* Wrappers de bajo nivel definidos en arquitectura/isr.asm */
extern void isr0_wrapper(void);
extern void isr13_wrapper(void);
extern void isr14_wrapper(void);
extern void irq0_timer_wrapper(void);
extern void teclado_isr_wrapper(void);

/* Manejador en C para excepciones criticas de CPU (vectores 0-31) */
void isr_excepcion_handler(registros_isr_t* regs);

#endif
