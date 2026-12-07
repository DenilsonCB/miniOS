#include "isr.h"
#include "../kernel/pantalla.h"

/*
 * isr.c - Manejador en C de excepciones criticas de la CPU x86 (vectores 0-31).
 * Permite diagnosticar fallos de hardware en tiempo de ejecucion, incluyendo la
 * lectura del registro CR2 ante un Page Fault (#PF, vector 14).
 */
void isr_excepcion_handler(registros_isr_t* regs) {
    pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
    pantalla_imprimir("\n[KERNEL PANIC] Excepcion de CPU detectada: ");

    if (regs->num_int == 0) {
        pantalla_imprimir("#DE Division por cero (Vector 0)\n");
    } else if (regs->num_int == 13) {
        pantalla_imprimir("#GP Fallo de Proteccion General (Vector 13)\n");
    } else if (regs->num_int == 14) {
        uint32_t dir_fallo = 0;
        __asm__ __volatile__("mov %%cr2, %0" : "=r"(dir_fallo));
        pantalla_imprimir("#PF Fallo de Pagina / Page Fault (Vector 14)\n");
        pantalla_imprimir("  Direccion lineal faltante (CR2): ");
        pantalla_imprimir_hex(dir_fallo);
        pantalla_imprimir("\n");
    } else {
        pantalla_imprimir("Vector ");
        pantalla_imprimir_int((int)regs->num_int);
        pantalla_imprimir("\n");
    }

    pantalla_imprimir("  EIP: ");
    pantalla_imprimir_hex(regs->eip);
    pantalla_imprimir("  Codigo de error: ");
    pantalla_imprimir_hex(regs->cod_error);
    pantalla_imprimir("\nSistema detenido de forma segura.\n");

    __asm__ __volatile__("cli");
    while (1) {
        __asm__ __volatile__("hlt");
    }
}
