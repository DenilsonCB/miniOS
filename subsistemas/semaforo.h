#ifndef SEMAFORO_H
#define SEMAFORO_H

#include "../kernel/pantalla.h"

// Definición básica de un Recurso protegido por un Semáforo (Mutex)
typedef struct {
    int id;               // Identificador del recurso (ej. 1 para Impresora, 2 para Disco)
    int en_uso;           // 0 = Libre, 1 = Ocupado
    int pid_dueno;        // ¿Qué proceso tiene el recurso actualmente?
    int pid_esperando;    // ¿Qué proceso está bloqueado esperando este recurso?
} semaforo_t;

// Funciones
void semaforos_inicializar();
int semaforo_adquirir(int recurso_id, int pid);
void semaforo_liberar(int recurso_id);

// Demostración interactiva
void demostrar_deadlock();

#endif
