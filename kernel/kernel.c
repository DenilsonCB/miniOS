#include "pantalla.h"
#include "teclado.h"
#include "timer.h"
#include "../arquitectura/gdt.h"
#include "../arquitectura/idt.h"
#include "../arquitectura/pic.h"
#include "../arquitectura/memoria.h"
#include "../arquitectura/syscall.h"
#include "../subsistemas/planificador.h"
#include "../subsistemas/semaforo.h"
#include "../subsistemas/threads.h"
#include "../subsistemas/deadlocks.h"
#include "../subsistemas/vfs.h"
#include "../usuario/shell.h"

/* Punto de entrada principal del Kernel en C, invocado desde boot/boot.asm */
void kernel_main(void) {
    /* 1. Driver de video VGA (0xB8000) y cursor hardware */
    pantalla_inicializar();

    /* 2. Segmentacion plana (GDT) y paginacion x86 + gestor PMM (16 MB) */
    inicializar_gdt();
    inicializar_paginacion();

    /* 3. Vector de interrupciones (IDT), excepciones CPU, PIC 8259, PIT, Teclado e int 0x80 */
    inicializar_idt();
    pic_remap();
    timer_inicializar(100);
    teclado_inicializar();
    syscall_inicializar();

    /* 4. Subsistemas del SO: Procesos, Semaforos, Threads, Deadlocks y VFS */
    planificador_inicializar();
    semaforos_inicializar();
    threads_inicializar();
    inicializar_detector_deadlocks();
    vfs_inicializar();

    /* 5. Habilitar interrupciones hardware globalmente (IF = 1) */
    __asm__ __volatile__("sti");

    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("=== miniOS v2.0 - Sistemas Operativos (EPIS - UNSA) ===\n\n");

    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("Subsistemas inicializados:\n");
    pantalla_imprimir("  [OK] Boot/GDT/IDT  | [OK] Memoria PMM 16MB (CR3/CR0)\n");
    pantalla_imprimir("  [OK] PIC/PIT 100Hz | [OK] E/S VGA + Teclado PS/2 RingBuffer\n");
    pantalla_imprimir("  [OK] Syscalls 0x80 | [OK] Procesos (PCB) + Planificadores\n");
    pantalla_imprimir("  [OK] Threads/Sync  | [OK] Deadlocks (RAG DFS + Banquero)\n");
    pantalla_imprimir("  [OK] VFS RAMDisk   | Modo Protegido x86 (32-bits)\n");

    pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
    pantalla_imprimir("\nKernel listo. Escribe 'help' para ver el catalogo de comandos.\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    iniciar_shell();
}
