#ifndef IDT_H
#define IDT_H

#include "../kernel/pantalla.h" // Para tipos de datos

// Estructura de una entrada en la IDT (define a dónde saltar cuando hay una interrupción)
struct idt_entrada {
    uint16_t base_inferior; // Parte baja de la dirección de la función
    uint16_t selector;      // Selector de segmento de código (será 0x08, nuestro segmento de código GDT)
    uint8_t  cero;          // Siempre cero
    uint8_t  banderas;      // Permisos y tipo
    uint16_t base_superior; // Parte alta de la dirección de la función
} __attribute__((packed));

// Descriptor de registro IDTR de 48 bits (limite de 16 bits + base lineal de 32 bits)
struct idt_puntero {
    uint16_t limite;
    uint32_t base;
} __attribute__((packed));

void inicializar_idt();
void configurar_puerta_idt(uint8_t num, uint32_t base, uint16_t selector, uint8_t banderas);

#endif
