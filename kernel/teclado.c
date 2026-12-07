#include "teclado.h"
#include "pantalla.h"
#include "../arquitectura/puertos.h"
#include "../arquitectura/pic.h"
#include "../arquitectura/idt.h"

#define TAM_BUFFER_TECLADO 64

/* Scancodes Set 1 para Shift izquierdo/derecho (make y break) */
#define SCANCODE_LSHIFT_DOWN 0x2A
#define SCANCODE_RSHIFT_DOWN 0x36
#define SCANCODE_LSHIFT_UP   0xAA
#define SCANCODE_RSHIFT_UP   0xB6

/* Tabla de scancodes Set 1 en modo normal (sin Shift) */
static const char kbdus_normal[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*',
    0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* Tabla de scancodes Set 1 con tecla Shift presionada (mayusculas y simbolos) */
static const char kbdus_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*',
    0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, '-', 0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* Buffer circular productor (ISR IRQ1) -> consumidor (Shell / Syscall) */
static volatile char buffer_teclado[TAM_BUFFER_TECLADO];
static volatile int idx_escritura = 0;
static volatile int idx_lectura = 0;
static volatile int shift_activo = 0;

/* Rutina de Servicio de Interrupcion (ISR) invocada por isr.asm ante IRQ1 */
void teclado_handler(void) {
    uint8_t scancode = inb(0x60);

    if (scancode == SCANCODE_LSHIFT_DOWN || scancode == SCANCODE_RSHIFT_DOWN) {
        shift_activo = 1;
    } else if (scancode == SCANCODE_LSHIFT_UP || scancode == SCANCODE_RSHIFT_UP) {
        shift_activo = 0;
    } else if (!(scancode & 0x80)) {
        /* Bit 7 apagado = Make code (tecla presionada) */
        char c = shift_activo ? kbdus_shift[scancode] : kbdus_normal[scancode];
        if (c != 0) {
            int siguiente = (idx_escritura + 1) % TAM_BUFFER_TECLADO;
            /* Solo insertamos si el buffer circular no esta lleno */
            if (siguiente != idx_lectura) {
                buffer_teclado[idx_escritura] = c;
                idx_escritura = siguiente;
            }
        }
    }

    /* Confirmar fin de interrupcion (EOI) al PIC 8259 para habilitar la siguiente IRQ1 */
    pic_enviar_eoi(1);
}

int teclado_hay_tecla(void) {
    return (idx_lectura != idx_escritura);
}

/* Lectura bloqueante con ahorro de CPU: duerme con HLT hasta la proxima interrupcion */
char teclado_obtener_tecla(void) {
    while (idx_lectura == idx_escritura) {
        __asm__ __volatile__("sti; hlt");
    }
    char c = buffer_teclado[idx_lectura];
    idx_lectura = (idx_lectura + 1) % TAM_BUFFER_TECLADO;
    return c;
}

extern void teclado_isr_wrapper(void);

void teclado_inicializar(void) {
    idx_escritura = 0;
    idx_lectura = 0;
    shift_activo = 0;

    /* Reprogramar PIC 8259 para mapear IRQ0-15 a vectores 32-47 */
    pic_remap();

    /* Registrar manejador de teclado en el vector 33 (IRQ1 remapeada por el PIC) */
    configurar_puerta_idt(33, (uint32_t)teclado_isr_wrapper, 0x08, 0x8E);
}
