#ifndef PUERTOS_H
#define PUERTOS_H

#include "../kernel/klibc.h"

/*
 * puertos.h - Interfaz de E/S mapeada en puertos (Port-Mapped I/O, arquitectura x86).
 * Permite leer y escribir registros de controladores hardware (PIC 8259, PIT 8254,
 * teclado PS/2 y controlador CRT de video VGA).
 */

uint8_t inb(uint16_t puerto);
void    outb(uint16_t puerto, uint8_t dato);
void    io_wait(void);

#endif
