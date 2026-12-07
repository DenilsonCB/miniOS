#ifndef GDT_H
#define GDT_H

#include "../kernel/pantalla.h" // Para usar uint8_t, uint16_t, uint32_t

// Estructura de una entrada (Descriptor) en la GDT
// Usamos __attribute__((packed)) para evitar que el compilador añada espacios ocultos
struct gdt_entrada {
    uint16_t limite_inferior; // Parte baja del tamaño del segmento
    uint16_t base_inferior;   // Parte baja de la dirección de inicio
    uint8_t  base_media;      // Parte media de la dirección de inicio
    uint8_t  acceso;          // Permisos (Kernel/Usuario, Código/Datos)
    uint8_t  granularidad;    // Parte alta del tamaño y banderas (ej. 32-bits)
    uint8_t  base_superior;   // Parte alta de la dirección de inicio
} __attribute__((packed));

// Descriptor de registro GDTR de 48 bits (limite de 16 bits + base lineal de 32 bits)
struct gdt_puntero {
    uint16_t limite; // Tamaño total de nuestra tabla GDT
    uint32_t base;   // Dirección en RAM donde empieza nuestra tabla
} __attribute__((packed));

// Funciones
void inicializar_gdt();

#endif
