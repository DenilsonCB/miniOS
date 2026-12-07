#include "planificador.h"
#include "../kernel/pantalla.h"

static pcb_t tabla_procesos[MAX_PROCESOS];
static int contador_pid = 1;
static int proceso_actual = -1;

/* Imprime un promedio (suma / n) con un decimal usando aritmetica entera de 32 bits */
static void imprimir_decimal_1(uint32_t suma, uint32_t n) {
    if (n == 0U) {
        pantalla_imprimir("0.0");
        return;
    }
    uint32_t decimas = (suma * 10U + (n / 2U)) / n;
    pantalla_imprimir_int((int)(decimas / 10U));
    pantalla_imprimir_char('.');
    pantalla_imprimir_int((int)(decimas % 10U));
}

void planificador_inicializar(void) {
    for (int i = 0; i < MAX_PROCESOS; i++) {
        tabla_procesos[i].pid = 0;
        tabla_procesos[i].estado = ESTADO_TERMINADO;
        tabla_procesos[i].recurso_esperado = -1;
    }
    contador_pid = 1;
    proceso_actual = -1;

    /* Proceso inicial del sistema: Shell interactiva (PID 1, continuo, prioridad 1) */
    int pid_shell = crear_proceso_ext("shell", 0, 1);
    if (pid_shell > 0) {
        tabla_procesos[0].estado = ESTADO_EJECUTANDO;
        proceso_actual = 0;
    }
}

int crear_proceso_ext(const char* nombre, uint32_t rafaga, int prioridad) {
    if (prioridad < 1) prioridad = 1;
    if (prioridad > 5) prioridad = 5;

    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == 0 || tabla_procesos[i].estado == ESTADO_TERMINADO) {
            tabla_procesos[i].pid = contador_pid++;
            kstrcpy(tabla_procesos[i].nombre, nombre, 16);
            tabla_procesos[i].estado = ESTADO_LISTO;
            tabla_procesos[i].prioridad = prioridad;
            tabla_procesos[i].rafaga_total = rafaga;
            tabla_procesos[i].rafaga_restante = rafaga;
            tabla_procesos[i].tiempo_cpu = 0;
            tabla_procesos[i].tiempo_espera = 0;
            tabla_procesos[i].recurso_esperado = -1;
            return tabla_procesos[i].pid;
        }
    }
    return -1;
}

int crear_proceso(const char* nombre) {
    return crear_proceso_ext(nombre, 4, 3);
}

pcb_t* proceso_obtener(int pid) {
    if (pid <= 0) {
        return (pcb_t*)0;
    }
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == pid) {
            return &tabla_procesos[i];
        }
    }
    return (pcb_t*)0;
}

int matar_proceso(int pid) {
    if (pid == 1) {
        return -2; /* Proteccion: no se permite terminar la Shell principal (PID 1) */
    }
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == pid && tabla_procesos[i].estado != ESTADO_TERMINADO) {
            tabla_procesos[i].estado = ESTADO_TERMINADO;
            tabla_procesos[i].rafaga_restante = 0;
            tabla_procesos[i].recurso_esperado = -1;
            if (proceso_actual == i) {
                proceso_actual = 0;
                tabla_procesos[0].estado = ESTADO_EJECUTANDO;
            }
            return 0;
        }
    }
    return -1;
}

void liberar_proceso_temporal(int pid) {
    if (pid <= 1) {
        return; /* Proteger la Shell principal (PID 1) */
    }
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == pid) {
            tabla_procesos[i].pid = 0;
            tabla_procesos[i].nombre[0] = '\0';
            tabla_procesos[i].estado = ESTADO_TERMINADO;
            tabla_procesos[i].rafaga_total = 0U;
            tabla_procesos[i].rafaga_restante = 0U;
            tabla_procesos[i].tiempo_cpu = 0U;
            tabla_procesos[i].tiempo_espera = 0U;
            tabla_procesos[i].recurso_esperado = -1;
            if (proceso_actual == i) {
                proceso_actual = 0;
                tabla_procesos[0].estado = ESTADO_EJECUTANDO;
            }
            return;
        }
    }
}

int proceso_cambiar_estado(int pid, estado_proceso_t nuevo_estado, int recurso_id) {
    pcb_t* p = proceso_obtener(pid);
    if (p == (pcb_t*)0) {
        return -1;
    }
    p->estado = nuevo_estado;
    p->recurso_esperado = (nuevo_estado == ESTADO_BLOQUEADO) ? recurso_id : -1;
    return 0;
}

int planificador_contar_activos(void) {
    int total = 0;
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid != 0 && tabla_procesos[i].estado != ESTADO_TERMINADO) {
            total++;
        }
    }
    return total;
}

void listar_procesos(void) {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("PID   NOMBRE          PRIO  CPU/RAF   ESTADO\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == 0) {
            continue;
        }
        pcb_t* p = &tabla_procesos[i];

        pantalla_imprimir_int_col(p->pid, 6);
        pantalla_imprimir_col(p->nombre, 16);
        pantalla_imprimir_int_col(p->prioridad, 6);

        /* Formato CPU/RAF (buffers amplios para cualquier entero de 32 bits) */
        char col_cpu[24];
        char tmp1[16], tmp2[16];
        kitoa((int)p->tiempo_cpu, tmp1);
        int pos = 0;
        for (int k = 0; tmp1[k] != '\0' && pos < 21; k++) col_cpu[pos++] = tmp1[k];
        col_cpu[pos++] = '/';
        if (p->rafaga_total == 0U) {
            col_cpu[pos++] = '-';
        } else {
            kitoa((int)p->rafaga_total, tmp2);
            for (int k = 0; tmp2[k] != '\0' && pos < 23; k++) col_cpu[pos++] = tmp2[k];
        }
        col_cpu[pos] = '\0';
        pantalla_imprimir_col(col_cpu, 10);

        if (p->estado == ESTADO_LISTO) {
            pantalla_imprimir("LISTO\n");
        } else if (p->estado == ESTADO_EJECUTANDO) {
            pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
            pantalla_imprimir("EJECUTANDO\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        } else if (p->estado == ESTADO_BLOQUEADO) {
            pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
            pantalla_imprimir("BLOQUEADO");
            if (p->recurso_esperado >= 0) {
                pantalla_imprimir("(R");
                pantalla_imprimir_int(p->recurso_esperado);
                pantalla_imprimir(")");
            }
            pantalla_imprimir("\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        } else if (p->estado == ESTADO_TERMINADO) {
            pantalla_cambiar_color(COLOR_GRIS_CLARO, COLOR_NEGRO);
            pantalla_imprimir("TERMINADO\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        } else {
            pantalla_imprimir("NUEVO\n");
        }
    }
}

int planificar_round_robin(uint32_t quantum) {
    if (quantum == 0U) {
        quantum = 2U;
    }

    /* Devolver el proceso en ejecucion a LISTO si sigue vivo */
    if (proceso_actual >= 0 && tabla_procesos[proceso_actual].estado == ESTADO_EJECUTANDO) {
        tabla_procesos[proceso_actual].estado = ESTADO_LISTO;
    }

    int intentos = 0;
    while (intentos < MAX_PROCESOS) {
        proceso_actual = (proceso_actual + 1) % MAX_PROCESOS;
        pcb_t* p = &tabla_procesos[proceso_actual];

        if (p->pid != 0 && p->estado == ESTADO_LISTO) {
            uint32_t ejecutado = quantum;
            if (p->rafaga_total > 0U) {
                if (p->rafaga_restante <= quantum) {
                    ejecutado = p->rafaga_restante;
                    p->rafaga_restante = 0U;
                } else {
                    p->rafaga_restante -= quantum;
                }
            }
            p->tiempo_cpu += ejecutado;

            /* Acumular tiempo de espera para los demas procesos LISTO */
            for (int j = 0; j < MAX_PROCESOS; j++) {
                if (j != proceso_actual && tabla_procesos[j].pid != 0 &&
                    tabla_procesos[j].estado == ESTADO_LISTO) {
                    tabla_procesos[j].tiempo_espera += ejecutado;
                }
            }

            if (p->rafaga_total > 0U && p->rafaga_restante == 0U) {
                p->estado = ESTADO_TERMINADO;
                /* Devolver control activo a la Shell principal al finalizar un proceso */
                tabla_procesos[0].estado = ESTADO_EJECUTANDO;
                proceso_actual = 0;
                pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
                pantalla_imprimir("[RR Q=");
                pantalla_imprimir_int((int)quantum);
                pantalla_imprimir("] PID ");
                pantalla_imprimir_int(p->pid);
                pantalla_imprimir(" (");
                pantalla_imprimir(p->nombre);
                pantalla_imprimir(") ejecuto ");
                pantalla_imprimir_int((int)ejecutado);
                pantalla_imprimir("u -> TERMINADO\n");
                pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
            } else {
                p->estado = ESTADO_EJECUTANDO;
                pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
                pantalla_imprimir("[RR Q=");
                pantalla_imprimir_int((int)quantum);
                pantalla_imprimir("] CPU -> PID ");
                pantalla_imprimir_int(p->pid);
                pantalla_imprimir(" (");
                pantalla_imprimir(p->nombre);
                pantalla_imprimir(") +");
                pantalla_imprimir_int((int)ejecutado);
                pantalla_imprimir("u (rest=");
                pantalla_imprimir_int((int)p->rafaga_restante);
                pantalla_imprimir(")\n");
                pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
            }
            return p->pid;
        }
        intentos++;
    }

    pantalla_imprimir("[RR] No hay procesos LISTO disponibles.\n");
    return -1;
}

void simular_planificacion_round_robin(void) {
    planificar_round_robin(2U);
}

/* Estructura auxiliar no destructiva para comparar FCFS, RR y Prioridades */
typedef struct {
    char nombre[16];
    uint32_t rafaga;
    int prioridad;
} tarea_sim_t;

void comparar_algoritmos_planificacion(void) {
    tarea_sim_t lote[MAX_PROCESOS];
    int n = 0;

    /* Recoger procesos de usuario con rafaga definida (sin alterar la tabla real) */
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid > 1 &&
            tabla_procesos[i].estado != ESTADO_TERMINADO &&
            tabla_procesos[i].rafaga_total > 0U) {
            kstrcpy(lote[n].nombre, tabla_procesos[i].nombre, 16);
            lote[n].rafaga = tabla_procesos[i].rafaga_total;
            lote[n].prioridad = tabla_procesos[i].prioridad;
            n++;
        }
    }

    /* Si hay menos de 3 procesos de usuario, usar lote canonico didactico de 4 tareas */
    if (n < 3) {
        n = 4;
        kstrcpy(lote[0].nombre, "P1", 16); lote[0].rafaga = 6; lote[0].prioridad = 3;
        kstrcpy(lote[1].nombre, "P2", 16); lote[1].rafaga = 2; lote[1].prioridad = 1;
        kstrcpy(lote[2].nombre, "P3", 16); lote[2].rafaga = 4; lote[2].prioridad = 2;
        kstrcpy(lote[3].nombre, "P4", 16); lote[3].rafaga = 3; lote[3].prioridad = 4;
    }

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("=== COMPARATIVA DE PLANIFICACION CPU (");
    pantalla_imprimir_int(n);
    pantalla_imprimir(" procesos) ===\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("Lote: ");
    for (int i = 0; i < n; i++) {
        pantalla_imprimir(lote[i].nombre);
        pantalla_imprimir("(raf=");
        pantalla_imprimir_int((int)lote[i].rafaga);
        pantalla_imprimir(",p=");
        pantalla_imprimir_int(lote[i].prioridad);
        pantalla_imprimir(") ");
    }
    pantalla_imprimir("\n");

    /* 1. FCFS (First-Come, First-Served) */
    uint32_t t = 0, fcfs_tw = 0, fcfs_tat = 0;
    for (int i = 0; i < n; i++) {
        fcfs_tw += t;
        t += lote[i].rafaga;
        fcfs_tat += t;
    }

    /* 2. Round Robin (Quantum = 2) */
    uint32_t rest[MAX_PROCESOS];
    for (int i = 0; i < n; i++) rest[i] = lote[i].rafaga;
    uint32_t rr_t = 0, rr_tw = 0, rr_tat = 0;
    int pendientes = n;
    while (pendientes > 0) {
        for (int i = 0; i < n; i++) {
            if (rest[i] > 0U) {
                uint32_t paso = (rest[i] > 2U) ? 2U : rest[i];
                rr_t += paso;
                rest[i] -= paso;
                if (rest[i] == 0U) {
                    rr_tat += rr_t;
                    rr_tw += (rr_t - lote[i].rafaga);
                    pendientes--;
                }
            }
        }
    }

    /* 3. Prioridades no apropiativo (menor numero = mayor prioridad) */
    int usado[MAX_PROCESOS];
    for (int i = 0; i < n; i++) usado[i] = 0;
    uint32_t pr_t = 0, pr_tw = 0, pr_tat = 0;
    pantalla_imprimir("Orden Prioridades: ");
    for (int step = 0; step < n; step++) {
        int mejor = -1;
        for (int i = 0; i < n; i++) {
            if (!usado[i] && (mejor == -1 || lote[i].prioridad < lote[mejor].prioridad)) {
                mejor = i;
            }
        }
        usado[mejor] = 1;
        pantalla_imprimir(lote[mejor].nombre);
        if (step < n - 1) pantalla_imprimir("->");
        pr_tw += pr_t;
        pr_t += lote[mejor].rafaga;
        pr_tat += pr_t;
    }
    pantalla_imprimir("\n");

    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("ALGORITMO          T_ESPERA_PROM   T_RETORNO_PROM\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    pantalla_imprimir_col("FCFS", 19);
    imprimir_decimal_1(fcfs_tw, (uint32_t)n);
    pantalla_imprimir(" u          ");
    imprimir_decimal_1(fcfs_tat, (uint32_t)n);
    pantalla_imprimir(" u\n");

    pantalla_imprimir_col("Round Robin (Q=2)", 19);
    imprimir_decimal_1(rr_tw, (uint32_t)n);
    pantalla_imprimir(" u          ");
    imprimir_decimal_1(rr_tat, (uint32_t)n);
    pantalla_imprimir(" u\n");

    pantalla_imprimir_col("Prioridades", 19);
    imprimir_decimal_1(pr_tw, (uint32_t)n);
    pantalla_imprimir(" u          ");
    imprimir_decimal_1(pr_tat, (uint32_t)n);
    pantalla_imprimir(" u\n");
}
