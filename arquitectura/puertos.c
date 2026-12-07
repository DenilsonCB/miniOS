#include "puertos.h"

/* Lee un byte (8 bits) desde el puerto de E/S especificado usando instruccion IN */
uint8_t inb(uint16_t puerto) {
    uint8_t resultado;
    __asm__ __volatile__("inb %1, %0" : "=a"(resultado) : "Nd"(puerto));
    return resultado;
}

/* Escribe un byte (8 bits) en el puerto de E/S especificado usando instruccion OUT */
void outb(uint16_t puerto, uint8_t dato) {
    __asm__ __volatile__("outb %0, %1" : : "a"(dato), "Nd"(puerto));
}

/* Pequeño retardo de bus E/S (~1-4 us) escribiendo en el puerto de diagnostico 0x80 */
void io_wait(void) {
    outb(0x80, 0);
}
