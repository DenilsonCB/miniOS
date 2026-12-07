#include "pantalla.h"
#include "teclado.h"
#include "timer.h"
#include "../arquitectura/gdt.h"
#include "../arquitectura/idt.h"
#include "../arquitectura/pic.h"
#include "../arquitectura/memoria.h"
#include "../arquitectura/syscall.h"
#include "../subsistemas/planificador.h"
#include "../subsistemas/vfs.h"
#include "../usuario/shell.h"

// Punto de entrada principal del Kernel, invocado tras el bootstrap (boot.asm)
void kernel_main() {
    // Inicialización del controlador VGA
    pantalla_inicializar();
    
    // Configuración de la Global Descriptor Table (Segmentación de memoria)
    inicializar_gdt();
    
    // Activar Paginación de Memoria Virtual
    inicializar_paginacion();

    // Configuración de la Interrupt Descriptor Table (Manejo de interrupciones base)
    inicializar_idt();
    
    // Reprogramacion del PIC 8259 y configuracion de IRQ0 (PIT), IRQ1 (Teclado) e int 0x80
    pic_remap();
    timer_inicializar(100);
    teclado_inicializar();
    syscall_inicializar();
    
    // Inicializar el subsistema de procesos (PCB y Planificador)
    planificador_inicializar();

    // Inicializar el Sistema de Archivos Virtual (RAMDisk)
    vfs_inicializar();

    // Habilitar interrupciones globalmente en la CPU
    __asm__ __volatile__("sti");

    // Título de bienvenida
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("=== Bienvenido a miniOS ===\n\n");
    
    // Verificación de estado de los subsistemas base
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("Cargando subsistemas...\n");
    pantalla_imprimir("- Driver VGA [OK]\n");
    pantalla_imprimir("- Memoria    [PAGINADA OK]\n");
    pantalla_imprimir("- GDT        [OK]\n");
    pantalla_imprimir("- IDT y PIC  [OK]\n");
    pantalla_imprimir("- Reloj PIT  [100 Hz OK]\n");
    pantalla_imprimir("- Teclado    [OK]\n");
    pantalla_imprimir("- Syscalls   [int 0x80 OK]\n");
    pantalla_imprimir("- Procesos   [OK]\n");
    pantalla_imprimir("- VFS/Disco  [OK]\n");
    
    pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
    pantalla_imprimir("\nEl Kernel se encuentra en ejecucion (Modo Protegido).\n");

    // En lugar de un bucle infinito aburrido, transferimos el control a la Shell del usuario
    iniciar_shell();
}