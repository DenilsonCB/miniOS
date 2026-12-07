#ifndef PANTALLA_H
#define PANTALLA_H

// Tipos de datos básicos (ya que no tenemos <stdint.h> de Linux)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

// Colores disponibles en modo VGA de texto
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

// Funciones expuestas al resto del sistema operativo
void pantalla_inicializar();
void pantalla_limpiar();
void pantalla_imprimir_char(char c);
void pantalla_imprimir(const char* string);
void pantalla_cambiar_color(uint8_t texto, uint8_t fondo);

#endif
