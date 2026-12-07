#ifndef PUERTOS_H
#define PUERTOS_H

#include "../kernel/pantalla.h" // Para usar uint8_t, uint16_t, etc.

// Funciones para interactuar con los puertos de Entrada/Salida (I/O) del hardware
uint8_t inb(uint16_t puerto);
void outb(uint16_t puerto, uint8_t dato);

#endif
