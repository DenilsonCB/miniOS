#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include "../kernel/pantalla.h" // Para usar los tipos uint32_t, etc.

// Estados posibles de un proceso en el ciclo de vida
typedef enum {
    ESTADO_NUEVO,
    ESTADO_LISTO,
    ESTADO_EJECUTANDO,
    ESTADO_BLOQUEADO,
    ESTADO_TERMINADO
} estado_proceso_t;

// Estructura del Bloque de Control de Procesos (PCB)
// Esta es la "ficha" que el SO guarda por cada programa que se ejecuta.
typedef struct {
    int pid;                  // Process ID (Identificador único)
    char nombre[16];          // Nombre del proceso (ej. "calculadora")
    estado_proceso_t estado;  // Estado actual del proceso
    uint32_t tiempo_cpu;      // Tiempo total simulado que ha usado la CPU
} pcb_t;

// Funciones del subsistema de procesos
void planificador_inicializar();
int crear_proceso(const char* nombre);
void listar_procesos();
void simular_planificacion_round_robin();

#endif
