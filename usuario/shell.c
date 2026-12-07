#include "shell.h"
#include "libsys.h"
#include "../kernel/pantalla.h"
#include "../kernel/timer.h"
#include "../arquitectura/memoria.h"
#include "../arquitectura/syscall.h"
#include "../subsistemas/planificador.h"
#include "../subsistemas/semaforo.h"
#include "../subsistemas/threads.h"
#include "../subsistemas/deadlocks.h"
#include "../subsistemas/vfs.h"

/* Extrae el siguiente token separado por espacios avanzando el puntero *cursor */
static int extraer_token(const char** cursor, char* destino, int max_len) {
    const char* p = *cursor;
    while (*p == ' ') p++;
    if (*p == '\0') {
        destino[0] = '\0';
        *cursor = p;
        return 0;
    }
    int i = 0;
    while (*p != '\0' && *p != ' ' && i < max_len - 1) {
        destino[i++] = *p++;
    }
    destino[i] = '\0';
    while (*p != '\0' && *p != ' ') p++;
    *cursor = p;
    return 1;
}

static void mostrar_ayuda(void) {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("Catalogo de Comandos miniOS (9 Subsistemas):\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("  Sistema  : help | clear | info | uptime | syscall\n");
    pantalla_imprimir("  Memoria  : mem | alloc <n> | free <marco> | v2p <hex>\n");
    pantalla_imprimir("  Procesos : ps | run [nom] [raf] [prio] | kill <pid> | rr [q] | sched\n");
    pantalla_imprimir("  Threads  : threads | race [mutex|nomutex] | prodcons\n");
    pantalla_imprimir("  Deadlock : deadlock [2|3] | banker\n");
    pantalla_imprimir("  VFS      : ls | touch <f> | write <f> <txt> | cat <f> | rm <f> | df\n");
}

/* Normaliza la linea: quita espacios iniciales/finales y colapsa espacios multiples */
static void normalizar_espacios(const char* entrada, char* salida, int max_len) {
    int i = 0;
    int j = 0;
    int previo_espacio = 1;

    while (entrada[i] != '\0' && j < max_len - 1) {
        char c = entrada[i++];
        if (c == ' ' || c == '\t') {
            if (!previo_espacio) {
                salida[j++] = ' ';
                previo_espacio = 1;
            }
        } else {
            salida[j++] = c;
            previo_espacio = 0;
        }
    }
    if (j > 0 && salida[j - 1] == ' ') {
        j--;
    }
    salida[j] = '\0';
}

static void procesar_comando(const char* entrada) {
    char comando[256];
    normalizar_espacios(entrada, comando, 256);

    if (comando[0] == '\0') {
        return;
    }

    if (kstrcmp(comando, "help") == 0) {
        mostrar_ayuda();
    } else if (kstrcmp(comando, "clear") == 0) {
        pantalla_limpiar();
    } else if (kstrcmp(comando, "info") == 0) {
        pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
        pantalla_imprimir("miniOS v2.0 - Proyecto Final de Sistemas Operativos (UNSA 2026-B)\n");
        pantalla_imprimir("Arq: x86 32-bits | Multiboot | PMM 16MB | PIT 100Hz | Syscalls 0x80\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    } else if (kstrcmp(comando, "uptime") == 0) {
        uint32_t ticks = sys_uptime_ticks();
        pantalla_imprimir("Uptime (via int 0x80 SYS_UPTIME): ");
        pantalla_imprimir_int((int)(ticks / 100U));
        pantalla_imprimir(" s (");
        pantalla_imprimir_int((int)ticks);
        pantalla_imprimir(" ticks @ 100 Hz)\n");
    } else if (kstrcmp(comando, "syscall") == 0) {
        pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Prueba de llamada al sistema via vector int 0x80:\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        uint32_t escritos = sys_write("  -> EAX=1 (SYS_WRITE) ejecutado desde libsys -> IDT[0x80] -> Kernel.\n");
        uint32_t ticks = sys_uptime_ticks();
        pantalla_imprimir("  -> Retorno SYS_WRITE=");
        pantalla_imprimir_int((int)escritos);
        pantalla_imprimir(" bytes | SYS_UPTIME=");
        pantalla_imprimir_int((int)ticks);
        pantalla_imprimir(" ticks | Total int 0x80=");
        pantalla_imprimir_int((int)syscall_obtener_total_invocaciones());
        pantalla_imprimir("\n");
    } else if (kstrcmp(comando, "mem") == 0) {
        sys_meminfo();
    } else if (kstrncmp(comando, "alloc ", 6) == 0 && comando[6] != '\0') {
        int n = katoi(&comando[6]);
        int marco = memoria_asignar_marcos(n);
        if (marco >= 0) {
            pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
            pantalla_imprimir("[PMM] Asignados ");
            pantalla_imprimir_int(n);
            pantalla_imprimir(" marco(s) desde marco #");
            pantalla_imprimir_int(marco);
            pantalla_imprimir(" (Dir fisica: ");
            pantalla_imprimir_hex((uint32_t)marco * TAM_PAGINA);
            pantalla_imprimir(")\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        } else {
            pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
            pantalla_imprimir("Error: Cantidad invalida o sin marcos contiguos disponibles.\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        }
    } else if (kstrncmp(comando, "free ", 5) == 0 && comando[5] != '\0') {
        int marco = katoi(&comando[5]);
        int res = memoria_liberar_marco(marco);
        if (res == 0) {
            pantalla_imprimir("[PMM] Marco #");
            pantalla_imprimir_int(marco);
            pantalla_imprimir(" liberado correctamente.\n");
        } else if (res == -2) {
            pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
            pantalla_imprimir("Error: Marco protegido (pertenece al Kernel/VGA).\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        } else {
            pantalla_imprimir("Error: Marco invalido o ya se encontraba libre.\n");
        }
    } else if (kstrncmp(comando, "v2p ", 4) == 0 && comando[4] != '\0') {
        uint32_t vaddr = katou_hex(&comando[4]);
        memoria_traducir_virtual(vaddr);
    } else if (kstrcmp(comando, "ps") == 0) {
        sys_ps();
    } else if (kstrcmp(comando, "run") == 0) {
        int pid = crear_proceso("programa");
        if (pid > 0) {
            pantalla_imprimir("Proceso creado: PID=");
            pantalla_imprimir_int(pid);
            pantalla_imprimir(" (programa, raf=4, prio=3)\n");
        } else {
            pantalla_imprimir("Error: Tabla de procesos llena.\n");
        }
    } else if (kstrncmp(comando, "run ", 4) == 0 && comando[4] != '\0') {
        const char* cur = &comando[4];
        char nom[16], s_raf[12], s_prio[12];
        extraer_token(&cur, nom, 16);
        int raf = extraer_token(&cur, s_raf, 12) ? katoi(s_raf) : 4;
        int prio = extraer_token(&cur, s_prio, 12) ? katoi(s_prio) : 3;
        if (raf <= 0) raf = 4;
        int pid = crear_proceso_ext(nom, (uint32_t)raf, prio);
        if (pid > 0) {
            pantalla_imprimir("Proceso creado: PID=");
            pantalla_imprimir_int(pid);
            pantalla_imprimir(" (");
            pantalla_imprimir(nom);
            pantalla_imprimir(", raf=");
            pantalla_imprimir_int(raf);
            pantalla_imprimir(", prio=");
            pantalla_imprimir_int(prio);
            pantalla_imprimir(")\n");
        } else {
            pantalla_imprimir("Error: Tabla de procesos llena.\n");
        }
    } else if (kstrncmp(comando, "kill ", 5) == 0 && comando[5] != '\0') {
        int pid = katoi(&comando[5]);
        int res = matar_proceso(pid);
        if (res == 0) {
            pantalla_imprimir("Proceso PID ");
            pantalla_imprimir_int(pid);
            pantalla_imprimir(" terminado.\n");
        } else if (res == -2) {
            pantalla_imprimir("Error: No se puede terminar la Shell (PID 1).\n");
        } else {
            pantalla_imprimir("Error: PID no encontrado o ya terminado.\n");
        }
    } else if (kstrcmp(comando, "rr") == 0) {
        planificar_round_robin(2U);
    } else if (kstrncmp(comando, "rr ", 3) == 0 && comando[3] != '\0') {
        int q = katoi(&comando[3]);
        planificar_round_robin((q > 0) ? (uint32_t)q : 2U);
    } else if (kstrcmp(comando, "sched") == 0) {
        comparar_algoritmos_planificacion();
    } else if (kstrcmp(comando, "threads") == 0) {
        threads_listar();
    } else if (kstrcmp(comando, "race") == 0 || kstrcmp(comando, "race nomutex") == 0) {
        threads_demo_condicion_carrera(0);
    } else if (kstrcmp(comando, "race mutex") == 0) {
        threads_demo_condicion_carrera(1);
    } else if (kstrcmp(comando, "prodcons") == 0) {
        threads_demo_productor_consumidor();
    } else if (kstrcmp(comando, "deadlock") == 0 || kstrcmp(comando, "deadlock 3") == 0) {
        deadlocks_demostrar_rag(3);
    } else if (kstrcmp(comando, "deadlock 2") == 0) {
        deadlocks_demostrar_rag(2);
    } else if (kstrcmp(comando, "banker") == 0) {
        deadlocks_demostrar_banquero();
    } else if (kstrcmp(comando, "ls") == 0) {
        vfs_listar_archivos();
    } else if (kstrcmp(comando, "df") == 0) {
        vfs_estadisticas();
    } else if (kstrncmp(comando, "touch ", 6) == 0 && comando[6] != '\0') {
        const char* nombre = &comando[6];
        if (vfs_crear_archivo(nombre) == 0) {
            pantalla_imprimir("Archivo creado: ");
            pantalla_imprimir(nombre);
            pantalla_imprimir("\n");
        } else {
            pantalla_imprimir("Error: El archivo ya existe o no hay inodos libres.\n");
        }
    } else if (kstrncmp(comando, "cat ", 4) == 0 && comando[4] != '\0') {
        const char* nombre = &comando[4];
        if (vfs_leer_archivo(nombre) != 0) {
            pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
            pantalla_imprimir("Error: Archivo no encontrado.\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        }
    } else if (kstrncmp(comando, "rm ", 3) == 0 && comando[3] != '\0') {
        const char* nombre = &comando[3];
        if (vfs_eliminar_archivo(nombre) == 0) {
            pantalla_imprimir("Archivo eliminado: ");
            pantalla_imprimir(nombre);
            pantalla_imprimir("\n");
        } else {
            pantalla_imprimir("Error: Archivo no encontrado.\n");
        }
    } else if (kstrncmp(comando, "write ", 6) == 0 && comando[6] != '\0') {
        const char* args = &comando[6];
        int sep = 0;
        while (args[sep] != ' ' && args[sep] != '\0') sep++;

        if (args[sep] == '\0') {
            pantalla_imprimir("Uso: write <archivo> <contenido>\n");
        } else {
            char nombre_temp[32];
            int lim = (sep < 31) ? sep : 31;
            for (int i = 0; i < lim; i++) nombre_temp[i] = args[i];
            nombre_temp[lim] = '\0';

            const char* contenido = &args[sep + 1];
            if (vfs_escribir_archivo(nombre_temp, contenido) == 0) {
                pantalla_imprimir("Escrito en: ");
                pantalla_imprimir(nombre_temp);
                pantalla_imprimir("\n");
            } else {
                pantalla_imprimir("Error: Archivo no encontrado. Crealo primero con touch.\n");
            }
        }
    } else {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Error: Comando no reconocido. Escribe 'help'.\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    }
}

void iniciar_shell(void) {
    char buffer[256];
    int posicion = 0;

    while (1) {
        pantalla_cambiar_color(COLOR_AZUL_CLARO, COLOR_NEGRO);
        sys_write("usuario@miniOS");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        sys_write("> ");

        posicion = 0;

        while (1) {
            char c = sys_getchar();

            if (c == '\n') {
                buffer[posicion] = '\0';
                pantalla_imprimir_char('\n');
                break;
            } else if (c == '\b') {
                if (posicion > 0) {
                    posicion--;
                    pantalla_imprimir_char('\b');
                }
            } else {
                if (posicion < 255) {
                    buffer[posicion++] = c;
                    pantalla_imprimir_char(c);
                }
            }
        }

        procesar_comando(buffer);
    }
}
