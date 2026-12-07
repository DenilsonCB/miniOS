#ifndef PCB_H
#define PCB_H

#include "../kernel/klibc.h"

/*
 * pcb.h - Bloque de Control de Procesos (Process Control Block).
 * Estructura fundamental del nucleo que describe el estado, prioridad,
 * consumo de CPU y bloqueos por recursos de cada proceso en el sistema.
 */

typedef enum {
    ESTADO_NUEVO = 0,
    ESTADO_LISTO,
    ESTADO_EJECUTANDO,
    ESTADO_BLOQUEADO,
    ESTADO_TERMINADO
} estado_proceso_t;

typedef struct {
    int pid;                  /* Identificador unico del proceso (PID >= 1) */
    char nombre[16];          /* Nombre corto del proceso */
    estado_proceso_t estado;  /* Estado actual en el diagrama de 5 estados */
    int prioridad;            /* 1 (maxima prioridad) .. 5 (minima prioridad) */
    uint32_t rafaga_total;    /* Burst time total requerido (0 = proceso continuo) */
    uint32_t rafaga_restante; /* Unidades de CPU pendientes para terminar */
    uint32_t tiempo_cpu;      /* Unidades totales de CPU ya ejecutadas */
    uint32_t tiempo_espera;   /* Unidades acumuladas esperando en cola LISTO */
    int recurso_esperado;     /* ID del recurso bloqueante (-1 si no esta bloqueado) */
} pcb_t;

#endif
