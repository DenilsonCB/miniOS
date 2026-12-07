#include "idt.h"

// La tabla IDT oficial tiene 256 entradas (del 0 al 255)
struct idt_entrada idt[256];
struct idt_puntero idtp;

// Declarada en idt_flush.asm
extern void idt_flush(uint32_t direccion_puntero);

// Función para registrar una interrupción en nuestra "Agenda Telefónica"
void configurar_puerta_idt(uint8_t num, uint32_t base, uint16_t selector, uint8_t banderas) {
    // La dirección de memoria donde está nuestra función (base) se divide en dos partes
    idt[num].base_inferior = base & 0xFFFF;
    idt[num].base_superior = (base >> 16) & 0xFFFF;

    idt[num].selector = selector; // Normalmente 0x08 (Segmento de Código de nuestra GDT)
    idt[num].cero = 0;
    
    // Las banderas dicen si la interrupción está presente y si es de Kernel o Usuario
    // (Ej. 0x8E = Presente, Anillo 0, Interrupción de 32-bits)
    idt[num].banderas = banderas;
}

// Inicializa la tabla IDT y la carga en el procesador
void inicializar_idt() {
    // Configuración del puntero IDT
    idtp.limite = (sizeof(struct idt_entrada) * 256) - 1;
    idtp.base = (uint32_t)&idt;

    // Inicializar las 256 entradas a cero
    uint8_t *idt_memoria = (uint8_t*)&idt;
    for (unsigned int i = 0; i < sizeof(struct idt_entrada) * 256; i++) {
        idt_memoria[i] = 0;
    }

    // Pendiente: Registrar las rutinas de servicio de interrupción (ISRs)
    // Ejemplo: configurar_puerta_idt(33, (uint32_t)teclado_isr, 0x08, 0x8E);

    // Cargar la IDT en el registro del procesador
    idt_flush((uint32_t)&idtp);
}