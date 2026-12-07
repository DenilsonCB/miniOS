#include "pic.h"

// Puertos de control y datos de los PICs (Maestro y Esclavo)
#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

// Comandos de inicialización del PIC
#define ICW1_INIT    0x10
#define ICW1_ICW4    0x01
#define ICW4_8086    0x01

void pic_remap() {
    // Iniciar secuencia de inicialización en modo cascada (ICW1)
    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);

    // ICW2: Desplazamiento (Offsets) de los vectores de interrupción
    outb(PIC1_DATA, 0x20); // El PIC Maestro iniciará en el vector 32 (0x20) de la IDT
    outb(PIC2_DATA, 0x28); // El PIC Esclavo iniciará en el vector 40 (0x28) de la IDT

    // ICW3: Configurar relación Maestro-Esclavo (Modo Cascada)
    outb(PIC1_DATA, 4);    // Informar al Maestro que el Esclavo está en IRQ2 (0000 0100)
    outb(PIC2_DATA, 2);    // Informar al Esclavo de su identidad en cascada (0000 0010)

    // ICW4: Entorno de operaciones (Modo x86)
    outb(PIC1_DATA, ICW4_8086);
    outb(PIC2_DATA, ICW4_8086);

    // Configurar las máscaras de interrupción:
    // 0xFD = 1111 1101 en binario. El '0' en la posición 1 habilita el IRQ1 (Teclado).
    // Todo lo demás queda en '1' (Deshabilitado/Enmascarado) para evitar que el Reloj (IRQ0) crashee el sistema.
    outb(PIC1_DATA, 0xFD); 
    outb(PIC2_DATA, 0xFF); // Deshabilita todas las interrupciones del Esclavo
}

void pic_enviar_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, 0x20); // EOI al Esclavo
    }
    outb(PIC1_COMMAND, 0x20);     // EOI al Maestro
}
