#ifndef TIMER_H
#define TIMER_H

#include "klibc.h"

/*
 * timer.h - Controlador del temporizador programable PIT 8253/8254 (IRQ0 -> Vector 32).
 * Genera interrupciones periodicas a frecuencia configurable (100 Hz = 1 tick cada 10 ms)
 * para medir tiempo real de ejecucion (uptime) y marcas temporales del sistema.
 */

void     timer_inicializar(uint32_t frecuencia_hz);
void     timer_handler(void);
uint32_t timer_obtener_ticks(void);
uint32_t timer_obtener_segundos(void);

#endif
