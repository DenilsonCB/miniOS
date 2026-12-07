#ifndef PANTALLA_H
#define PANTALLA_H

#include "klibc.h"

/* Paleta estandar de 16 colores para modo texto VGA (80x25 en 0xB8000) */
enum vga_color {
    COLOR_NEGRO = 0,
    COLOR_AZUL = 1,
    COLOR_VERDE = 2,
    COLOR_CYAN = 3,
    COLOR_ROJO = 4,
    COLOR_MAGENTA = 5,
    COLOR_CAFE = 6,
    COLOR_GRIS_CLARO = 7,
    COLOR_GRIS_OSCURO = 8,
    COLOR_AZUL_CLARO = 9,
    COLOR_VERDE_CLARO = 10,
    COLOR_CYAN_CLARO = 11,
    COLOR_ROJO_CLARO = 12,
    COLOR_MAGENTA_CLARO = 13,
    COLOR_AMARILLO = 14,
    COLOR_BLANCO = 15,
};

/* Interfaz del controlador de pantalla VGA (E/S mapeada en memoria 0xB8000) */
void pantalla_inicializar(void);
void pantalla_limpiar(void);
void pantalla_imprimir_char(char c);
void pantalla_imprimir(const char* string);
void pantalla_cambiar_color(uint8_t texto, uint8_t fondo);

/* Utilidades de formato numerico y alineacion de columnas para tablas del SO */
void pantalla_imprimir_int(int valor);
void pantalla_imprimir_hex(uint32_t valor);
void pantalla_imprimir_col(const char* texto, int ancho);
void pantalla_imprimir_int_col(int valor, int ancho);

#endif
