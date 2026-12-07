#ifndef PIC_H
#define PIC_H

#include "puertos.h"

// Reprograma el Programmable Interrupt Controller (PIC) para evitar conflictos con excepciones de la CPU
void pic_remap();

// Envía la señal de "Fin de Interrupción" (End of Interrupt - EOI) al PIC
void pic_enviar_eoi(uint8_t irq);

#endif
