#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include "pcb.h"

#define MAX_PROCESOS 12

/* Gestion de tabla de procesos y ciclo de vida (PCB) */
void   planificador_inicializar(void);
int    crear_proceso(const char* nombre);
int    crear_proceso_ext(const char* nombre, uint32_t rafaga, int prioridad);
int    matar_proceso(int pid);
void   liberar_proceso_temporal(int pid);
int    proceso_cambiar_estado(int pid, estado_proceso_t nuevo_estado, int recurso_id);
pcb_t* proceso_obtener(int pid);
int    planificador_contar_activos(void);
void   listar_procesos(void);

/* Algoritmos de planificacion de CPU */
int    planificar_round_robin(uint32_t quantum);
void   simular_planificacion_round_robin(void);
void   comparar_algoritmos_planificacion(void);

#endif
