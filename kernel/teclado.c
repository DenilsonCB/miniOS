#include "teclado.h"
#include "pantalla.h"
#include "../arquitectura/puertos.h"
#include "../arquitectura/pic.h"
#include "../arquitectura/idt.h"

// Mapa básico de Scancodes (Set 1) de teclado en inglés para las letras y números principales
// Un teclado real requiere mapas más complejos para shift, ctrl, etc.
static const char kbdus[128] =
{
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', /* 9 */
  '9', '0', '-', '=', '\b', /* Backspace */
  '\t',         /* Tab */
  'q', 'w', 'e', 'r',   /* 19 */
  't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', /* Enter key */
    0,          /* 29   - Control */
  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', /* 39 */
 '\'', '`',   0,        /* Left shift */
 '\\', 'z', 'x', 'c', 'v', 'b', 'n',            /* 49 */
  'm', ',', '.', '/',   0,              /* Right shift */
  '*',
    0,  /* Alt */
  ' ',  /* Space bar */
    0,  /* Caps lock */
    0,  /* 59 - F1 key ... > */
    0,   0,   0,   0,   0,   0,   0,   0,
    0,  /* < ... F10 */
    0,  /* 69 - Num lock*/
    0,  /* Scroll Lock */
    0,  /* Home key */
    0,  /* Up Arrow */
    0,  /* Page Up */
  '-',
    0,  /* Left Arrow */
    0,
    0,  /* Right Arrow */
  '+',
    0,  /* 79 - End key*/
    0,  /* Down Arrow */
    0,  /* Page Down */
    0,  /* Insert Key */
    0,  /* Delete Key */
    0,   0,   0,
    0,  /* F11 Key */
    0,  /* F12 Key */
    0, /* All other keys are undefined */
};

// Variable volátil para comunicar el ISR con el código principal
static volatile char tecla_presionada = 0;

// Rutina de Servicio de Interrupción (ISR) para el Teclado
void teclado_handler() {
    uint8_t scancode = inb(0x60);

    // Si el bit más significativo está apagado, es "Key Pressed" (Make code)
    if (!(scancode & 0x80)) {
        char c = kbdus[scancode];
        if (c != 0) {
            tecla_presionada = c; // Guardamos la tecla en lugar de imprimirla
        }
    }

    // Informar al PIC que hemos procesado la interrupción
    pic_enviar_eoi(1);
}

// Función bloqueante que espera hasta que el usuario presione una tecla
char teclado_obtener_tecla() {
    while (tecla_presionada == 0) {
        // Bucle de espera (Polling). En un OS avanzado usaríamos 'hlt' para dormir la CPU.
    }
    char c = tecla_presionada;
    tecla_presionada = 0; // Limpiamos el buffer
    return c;
}

// Inicialización
// Enlaza la interrupción 33 a nuestro wrapper y reprograma el PIC
extern void teclado_isr_wrapper(); // Referencia a isr.asm

void teclado_inicializar() {
    // Reprogramar el PIC Maestro/Esclavo para mapear IRQ0-15 a Interrupciones 32-47
    pic_remap();

    // Configurar la IDT para la interrupción del teclado (IRQ1 -> Interrupción 33)
    configurar_puerta_idt(33, (uint32_t)teclado_isr_wrapper, 0x08, 0x8E);
}
