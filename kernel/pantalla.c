#include "pantalla.h"
#include "../arquitectura/puertos.h"

#define VGA_ANCHO 80
#define VGA_ALTO  25

/* Puertos del controlador CRT VGA para actualizar la posicion del cursor hardware */
#define VGA_CTRL_REG 0x3D4
#define VGA_DATA_REG 0x3D5

static uint16_t* const buffer_vga = (uint16_t*)0xB8000;
static int cursor_x = 0;
static int cursor_y = 0;
static uint8_t color_actual = 0x0F;

/* Empaqueta caracter ASCII (byte bajo) y atributo de color (byte alto) en 16 bits */
static uint16_t crear_entrada_vga(unsigned char caracter, uint8_t color) {
    return (uint16_t)caracter | ((uint16_t)color << 8);
}

/* Sincroniza el cursor parpadeante hardware VGA con las coordenadas (cursor_x, cursor_y) */
static void pantalla_actualizar_cursor_hw(void) {
    uint16_t pos = (uint16_t)(cursor_y * VGA_ANCHO + cursor_x);
    outb(VGA_CTRL_REG, 14);
    outb(VGA_DATA_REG, (uint8_t)((pos >> 8) & 0xFF));
    outb(VGA_CTRL_REG, 15);
    outb(VGA_DATA_REG, (uint8_t)(pos & 0xFF));
}

void pantalla_cambiar_color(uint8_t texto, uint8_t fondo) {
    color_actual = (uint8_t)(texto | (fondo << 4));
}

void pantalla_limpiar(void) {
    for (int y = 0; y < VGA_ALTO; y++) {
        for (int x = 0; x < VGA_ANCHO; x++) {
            buffer_vga[y * VGA_ANCHO + x] = crear_entrada_vga(' ', color_actual);
        }
    }
    cursor_x = 0;
    cursor_y = 0;
    pantalla_actualizar_cursor_hw();
}

void pantalla_inicializar(void) {
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_limpiar();
}

/* Desplaza todo el contenido una fila hacia arriba al superar la fila 24 */
static void pantalla_scroll(void) {
    for (int y = 1; y < VGA_ALTO; y++) {
        for (int x = 0; x < VGA_ANCHO; x++) {
            buffer_vga[(y - 1) * VGA_ANCHO + x] = buffer_vga[y * VGA_ANCHO + x];
        }
    }
    for (int x = 0; x < VGA_ANCHO; x++) {
        buffer_vga[(VGA_ALTO - 1) * VGA_ANCHO + x] = crear_entrada_vga(' ', color_actual);
    }
    cursor_x = 0;
    cursor_y = VGA_ALTO - 1;
}

void pantalla_imprimir_char(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
        } else if (cursor_y > 0) {
            cursor_y--;
            cursor_x = VGA_ANCHO - 1;
        }
        buffer_vga[cursor_y * VGA_ANCHO + cursor_x] = crear_entrada_vga(' ', color_actual);
        pantalla_actualizar_cursor_hw();
        return;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 4) & ~3;
    } else {
        buffer_vga[cursor_y * VGA_ANCHO + cursor_x] = crear_entrada_vga((unsigned char)c, color_actual);
        cursor_x++;
    }

    if (cursor_x >= VGA_ANCHO) {
        cursor_x = 0;
        cursor_y++;
    }
    if (cursor_y >= VGA_ALTO) {
        pantalla_scroll();
    }
    pantalla_actualizar_cursor_hw();
}

void pantalla_imprimir(const char* string) {
    for (int i = 0; string[i] != '\0'; i++) {
        pantalla_imprimir_char(string[i]);
    }
}

void pantalla_imprimir_int(int valor) {
    char buf[16];
    kitoa(valor, buf);
    pantalla_imprimir(buf);
}

void pantalla_imprimir_hex(uint32_t valor) {
    char buf[12];
    kutoa_hex(valor, buf);
    pantalla_imprimir(buf);
}

void pantalla_imprimir_col(const char* texto, int ancho) {
    int len = kstrlen(texto);
    pantalla_imprimir(texto);
    for (int i = len; i < ancho; i++) {
        pantalla_imprimir_char(' ');
    }
}

void pantalla_imprimir_int_col(int valor, int ancho) {
    char buf[16];
    kitoa(valor, buf);
    pantalla_imprimir_col(buf, ancho);
}
