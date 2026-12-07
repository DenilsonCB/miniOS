#ifndef DEADLOCKS_H
#define DEADLOCKS_H

#include "../kernel/klibc.h"

/*
 * deadlocks.h - Subsistema de Deteccion, Recuperacion y Evitacion de Interbloqueos.
 * Implementa dos mecanismos complementarios de la teoria de SO:
 *   1) Deteccion general de ciclos mediante DFS (3 colores) sobre el Grafo de
 *      Asignacion de Recursos (RAG) para N procesos y M recursos + recuperacion.
 *   2) Evitacion preventiva mediante el Algoritmo del Banquero de Dijkstra O(m * n^2).
 */

#define MAX_PROC_DL 10
#define MAX_REC_DL  4

void inicializar_detector_deadlocks(void);
int  verificar_deadlocks(void);
void deadlocks_demostrar_rag(int num_procesos);
void deadlocks_demostrar_banquero(void);

#endif
