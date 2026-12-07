#include "pantalla.h"

static const int VGA_ANCHO = 80;
static const int VGA_ALTO = 25;
static uint16_t* buffer_vga = (uint16_t*) 0xB8000;

static int cursor_x;
static int cursor_y;
static uint8_t color_actual;

// Función interna para combinar texto y color en 2 Bytes
static uint16_t crear_entrada_vga(unsigned char caracter, uint8_t color) {
    return (uint16_t) caracter | (uint16_t) color << 8;
}

void pantalla_cambiar_color(uint8_t texto, uint8_t fondo) {
    color_actual = texto | fondo << 4;
}

void pantalla_limpiar() {
    for (int y = 0; y < VGA_ALTO; y++) {
        for (int x = 0; x < VGA_ANCHO; x++) {
            const int indice = y * VGA_ANCHO + x;
            buffer_vga[indice] = crear_entrada_vga(' ', color_actual);
        }
    }
    cursor_x = 0;
    cursor_y = 0;
}

void pantalla_inicializar() {
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_limpiar();
}

// Función auxiliar para subir el texto una línea
static void pantalla_scroll() {
    // Mover filas hacia arriba
    for (int y = 1; y < VGA_ALTO; y++) {
        for (int x = 0; x < VGA_ANCHO; x++) {
            buffer_vga[(y - 1) * VGA_ANCHO + x] = buffer_vga[y * VGA_ANCHO + x];
        }
    }
    // Limpiar última fila
    for (int x = 0; x < VGA_ANCHO; x++) {
        buffer_vga[(VGA_ALTO - 1) * VGA_ANCHO + x] = crear_entrada_vga(' ', color_actual);
    }
    // Reposicionar el cursor al inicio de la última fila
    cursor_x = 0;
    cursor_y = VGA_ALTO - 1;
}

void pantalla_imprimir_char(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\b') {
        // Manejo de la tecla Retroceso (Backspace)
        if (cursor_x > 0) {
            cursor_x--;
        } else if (cursor_y > 0) {
            cursor_y--;
            cursor_x = VGA_ANCHO - 1;
        }
        // Borrar el carácter en la posición actual del cursor
        const int indice = cursor_y * VGA_ANCHO + cursor_x;
        buffer_vga[indice] = crear_entrada_vga(' ', color_actual);
        return; // Salimos temprano para no avanzar el cursor de nuevo
    } else {
        const int indice = cursor_y * VGA_ANCHO + cursor_x;
        buffer_vga[indice] = crear_entrada_vga((unsigned char)c, color_actual);
        cursor_x++;
    }

    if (cursor_x >= VGA_ANCHO) {
        cursor_x = 0;
        cursor_y++;
    }
    
    // Si nos pasamos del alto, hacemos scroll
    if (cursor_y >= VGA_ALTO) {
        pantalla_scroll();
    }
}

void pantalla_imprimir(const char* string) {
    for (int i = 0; string[i] != '\0'; i++) {
        pantalla_imprimir_char(string[i]);
    }
}
