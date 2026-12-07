#ifndef THREADS_H
#define THREADS_H

#include "pcb.h"

/*
 * threads.h - Subsistema de Hilos de Nucleo (Threads) y Bloque de Control de Hilo (TCB).
 * A diferencia de los procesos, varios hilos pertenecen al mismo pid_padre y comparten
 * directamente el mismo espacio de memoria (variables globales / buffer compartido).
 */

#define MAX_THREADS 8

typedef struct {
    int tid;                      /* Thread ID unico */
    int pid_padre;                /* PID del proceso propietario */
    char nombre[16];              /* Nombre del hilo */
    estado_proceso_t estado;      /* Estado actual del hilo */
    uint32_t pasos_ejecutados;    /* Operaciones ejecutadas por el hilo */
    int* ptr_memoria_compartida;  /* Puntero al dato compartido en memoria */
} tcb_t;

void threads_inicializar(void);
int  thread_crear(int pid_padre, const char* nombre, int* var_compartida);
void threads_listar(void);

/* Experimentos clasicos de concurrencia y sincronizacion */
void threads_demo_condicion_carrera(int usar_mutex);
void threads_demo_productor_consumidor(void);

#endif
