#include "timer.h"
#include "../arquitectura/puertos.h"
#include "../arquitectura/pic.h"
#include "../arquitectura/idt.h"
#include "../arquitectura/isr.h"

/* Frecuencia base del oscilador del chip PIT 8253/8254: 1.193180 MHz */
#define PIT_FREQ_BASE 1193180U
#define PIT_CANAL0    0x40
#define PIT_COMANDO   0x43

static volatile uint32_t ticks_sistema = 0;
static uint32_t frecuencia_configurada = 100U;

void timer_handler(void) {
    ticks_sistema++;
    /* Confirmar fin de interrupcion al PIC Maestro para IRQ0 */
    pic_enviar_eoi(0);
}

void timer_inicializar(uint32_t frecuencia_hz) {
    if (frecuencia_hz == 0) {
        frecuencia_hz = 100U;
    }
    frecuencia_configurada = frecuencia_hz;
    ticks_sistema = 0;

    uint32_t divisor = PIT_FREQ_BASE / frecuencia_hz;

    /* Canal 0, modo acceso lo/hi byte, modo 3 (onda cuadrada), formato binario */
    outb(PIT_COMANDO, 0x36);
    outb(PIT_CANAL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CANAL0, (uint8_t)((divisor >> 8) & 0xFF));

    /* Registrar IRQ0 en el vector 32 de la IDT */
    configurar_puerta_idt(32, (uint32_t)irq0_timer_wrapper, 0x08, 0x8E);
}

uint32_t timer_obtener_ticks(void) {
    return ticks_sistema;
}

uint32_t timer_obtener_segundos(void) {
    return ticks_sistema / frecuencia_configurada;
}
