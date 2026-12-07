#ifndef SEMAFORO_H
#define SEMAFORO_H

#include "../kernel/klibc.h"

/*
 * semaforo.h - Primitivas de sincronizacion del nucleo: Semaforos Contadores y Mutex.
 * Un semaforo inicializado con valor = 1 actua como Mutex (exclusion mutua binaria);
 * con valor = N controla el acceso concurrente a N instancias o cupos disponibles.
 */

#define MAX_SEMAFOROS 6
#define MAX_COLA_SEM  8

typedef struct {
    int id;                        /* Identificador del semaforo */
    char nombre[16];               /* Nombre descriptivo (ej. "mutex", "vacios") */
    int valor;                     /* Contador S (>= 0 cupos libres, 0 = sin cupos) */
    int pid_dueno;                 /* PID/TID que retiene el semaforo binario (-1 libre) */
    int cola_espera[MAX_COLA_SEM]; /* Cola FIFO de procesos/hilos bloqueados */
    int cantidad_espera;           /* Numero actual de elementos en la cola FIFO */
} semaforo_t;

void semaforos_inicializar(void);
int  semaforo_configurar(int id, const char* nombre, int valor_inicial);
int  semaforo_wait(int id, int pid);
int  semaforo_signal(int id);
int  semaforo_obtener_valor(int id);

/* Alias compatibles para mutex binario */
int  semaforo_adquirir(int recurso_id, int pid);
void semaforo_liberar(int recurso_id);

/* Puerta temporal mantenida hasta activar subsistemas/deadlocks.c */
void demostrar_deadlock(void);

#endif
