#ifndef TECLADO_H
#define TECLADO_H

/*
 * teclado.h - Controlador de teclado PS/2 (IRQ1 -> Vector 33 en la IDT).
 * Emplea un buffer circular de E/S en modo interrupcion para evitar perdida
 * de caracteres ante pulsaciones consecutivas rapidas.
 */

void teclado_inicializar(void);
char teclado_obtener_tecla(void);
int  teclado_hay_tecla(void);

#endif
