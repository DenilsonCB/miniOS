#ifndef LIBSYS_H
#define LIBSYS_H

#include "../kernel/klibc.h"

/*
 * libsys.h - Biblioteca de espacio de usuario (equivalente didactico a unistd.h).
 * Encapsula la instruccion de trampa por software 'int $0x80' para invocar
 * servicios del nucleo sin acoplar directamente la Shell a los drivers.
 */

uint32_t syscall_invocar(uint32_t num, uint32_t arg1, uint32_t arg2);

uint32_t sys_write(const char* texto);
char     sys_getchar(void);
uint32_t sys_uptime_ticks(void);
uint32_t sys_ps(void);
uint32_t sys_meminfo(void);
uint32_t sys_yield(void);

#endif
