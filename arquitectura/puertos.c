#include "puertos.h"

// Lee un byte (8 bits) desde el puerto especificado
uint8_t inb(uint16_t puerto) {
    uint8_t resultado;
    // Utilizamos ensamblador en línea (inline assembly) de GCC
    // 'in' lee del puerto definido en 'dx' y lo guarda en 'al'
    __asm__ __volatile__("inb %1, %0" : "=a"(resultado) : "Nd"(puerto));
    return resultado;
}

// Escribe un byte (8 bits) en el puerto especificado
void outb(uint16_t puerto, uint8_t dato) {
    // 'out' toma el dato de 'al' y lo envía al puerto en 'dx'
    __asm__ __volatile__("outb %0, %1" : : "a"(dato), "Nd"(puerto));
}
