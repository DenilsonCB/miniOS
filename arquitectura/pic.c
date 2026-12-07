#include "pic.h"

/* Puertos de control y datos de los PICs 8259 (Maestro y Esclavo) */
#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

/* Palabras de control de inicializacion (ICW1-ICW4) */
#define ICW1_INIT    0x10
#define ICW1_ICW4    0x01
#define ICW4_8086    0x01

void pic_remap(void) {
    /* ICW1: Iniciar secuencia de inicializacion en modo cascada */
    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4); io_wait();

    /* ICW2: Remapear IRQs a vectores 32-47 para evitar colision con excepciones 0-31 */
    outb(PIC1_DATA, 0x20); io_wait(); /* Maestro: IRQ0-7  -> Vectores 32-39 */
    outb(PIC2_DATA, 0x28); io_wait(); /* Esclavo: IRQ8-15 -> Vectores 40-47 */

    /* ICW3: Conexion Maestro-Esclavo a traves de la linea IRQ2 */
    outb(PIC1_DATA, 0x04); io_wait();
    outb(PIC2_DATA, 0x02); io_wait();

    /* ICW4: Modo de operacion x86 (8086/88) */
    outb(PIC1_DATA, ICW4_8086); io_wait();
    outb(PIC2_DATA, ICW4_8086); io_wait();

    /*
     * Mascaras de interrupcion (OCW1): un bit en 0 habilita la linea IRQ.
     * 0xFC = 1111 1100 en binario -> habilita IRQ0 (Reloj PIT) e IRQ1 (Teclado PS/2).
     */
    outb(PIC1_DATA, 0xFC);
    outb(PIC2_DATA, 0xFF);
}

void pic_enviar_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, 0x20);
    }
    outb(PIC1_COMMAND, 0x20);
}
