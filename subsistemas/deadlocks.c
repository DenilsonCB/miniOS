#include "deadlocks.h"
#include "planificador.h"
#include "../kernel/pantalla.h"

static const char* nombres_recursos[MAX_REC_DL] = {
    "Impresora",
    "Disco",
    "Scanner",
    "Red"
};

/* Representacion del Grafo de Asignacion de Recursos (RAG) para instancia unica */
static int pids_registrados[MAX_PROC_DL];      /* PID en cada nodo proceso (-1 si vacio) */
static int dueno_recurso[MAX_REC_DL];          /* Arista R_j -> P_idx (-1 si libre) */
static int recurso_solicitado[MAX_PROC_DL];    /* Arista P_idx -> R_j (-1 si no espera) */

/* Estado auxiliar para DFS de 3 colores (0=Blanco, 1=Gris/En Pila, 2=Negro) */
static int dfs_color[MAX_PROC_DL];
static int dfs_padre[MAX_PROC_DL];
static int ciclo_nodos[MAX_PROC_DL];
static int ciclo_len = 0;

void inicializar_detector_deadlocks(void) {
    for (int i = 0; i < MAX_PROC_DL; i++) {
        pids_registrados[i] = -1;
        recurso_solicitado[i] = -1;
    }
    for (int r = 0; r < MAX_REC_DL; r++) {
        dueno_recurso[r] = -1;
    }
    ciclo_len = 0;
}

static int rag_solicitar_recurso(int p_idx, int r_id) {
    if (p_idx < 0 || p_idx >= MAX_PROC_DL || r_id < 0 || r_id >= MAX_REC_DL) {
        return 0;
    }
    if (dueno_recurso[r_id] == -1) {
        dueno_recurso[r_id] = p_idx;
        return 1; /* Asignado */
    }
    /* Recurso ocupado: crear arista de espera P_idx -> R_id y bloquear PCB real */
    recurso_solicitado[p_idx] = r_id;
    proceso_cambiar_estado(pids_registrados[p_idx], ESTADO_BLOQUEADO, r_id);
    return 0; /* Bloqueado */
}

/* Busqueda en profundidad (DFS 3 colores) sobre el grafo de espera P_u -> P_v */
static int dfs_buscar_ciclo(int u) {
    dfs_color[u] = 1; /* Gris: actualmente en la pila de recursion */

    int r_esperado = recurso_solicitado[u];
    if (r_esperado != -1) {
        int v = dueno_recurso[r_esperado];
        if (v != -1 && pids_registrados[v] != -1) {
            if (dfs_color[v] == 1) {
                /* Arista de retroceso encontrada: reconstruir ciclo exacto */
                int temp[MAX_PROC_DL];
                int tlen = 0;
                int actual = u;
                temp[tlen++] = v;
                while (actual != v && actual != -1 && tlen < MAX_PROC_DL) {
                    temp[tlen++] = actual;
                    actual = dfs_padre[actual];
                }
                ciclo_len = 0;
                for (int i = tlen - 1; i >= 0; i--) {
                    ciclo_nodos[ciclo_len++] = temp[i];
                }
                return 1;
            }
            if (dfs_color[v] == 0) {
                dfs_padre[v] = u;
                if (dfs_buscar_ciclo(v)) {
                    return 1;
                }
            }
        }
    }

    dfs_color[u] = 2; /* Negro: completamente explorado sin ciclos */
    return 0;
}

int verificar_deadlocks(void) {
    for (int i = 0; i < MAX_PROC_DL; i++) {
        dfs_color[i] = 0;
        dfs_padre[i] = -1;
    }
    ciclo_len = 0;

    for (int i = 0; i < MAX_PROC_DL; i++) {
        if (pids_registrados[i] != -1 && dfs_color[i] == 0) {
            if (dfs_buscar_ciclo(i)) {
                return 1;
            }
        }
    }
    return 0;
}

void deadlocks_demostrar_rag(int num_procesos) {
    if (num_procesos != 2 && num_procesos != 3) {
        num_procesos = 3;
    }

    inicializar_detector_deadlocks();

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("=== DETECCION DE DEADLOCKS (RAG + DFS, ");
    pantalla_imprimir_int(num_procesos);
    pantalla_imprimir(" PROCESOS) ===\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    /* Crear procesos temporales en la tabla de PCBs para la demostracion */
    const char* nombres_p[3] = { "dl_procA", "dl_procB", "dl_procC" };
    int creados_demo[3] = { 0, 0, 0 };
    for (int i = 0; i < num_procesos; i++) {
        int pid = crear_proceso_ext(nombres_p[i], 4, 2);
        if (pid > 0) {
            creados_demo[i] = 1;
        } else {
            /* Si la tabla esta llena, reutilizamos IDs logicos para la prueba */
            pid = 50 + i;
        }
        pids_registrados[i] = pid;
    }

    /* Fase 1: Cada proceso adquiere su recurso inicial R_i */
    for (int i = 0; i < num_procesos; i++) {
        rag_solicitar_recurso(i, i);
        pantalla_imprimir("  P");
        pantalla_imprimir_int(pids_registrados[i]);
        pantalla_imprimir(" adquiere R");
        pantalla_imprimir_int(i);
        pantalla_imprimir(" (");
        pantalla_imprimir(nombres_recursos[i]);
        pantalla_imprimir(")\n");
    }

    /* Fase 2: Cada proceso solicita el recurso del siguiente formando ciclo cerrado */
    for (int i = 0; i < num_procesos; i++) {
        int r_sig = (i + 1) % num_procesos;
        rag_solicitar_recurso(i, r_sig);
        pantalla_imprimir("  P");
        pantalla_imprimir_int(pids_registrados[i]);
        pantalla_imprimir(" solicita R");
        pantalla_imprimir_int(r_sig);
        pantalla_imprimir(" (");
        pantalla_imprimir(nombres_recursos[r_sig]);
        pantalla_imprimir(") -> BLOQUEADO\n");
    }

    /* Fase 3: Ejecutar detector DFS generalizado */
    if (verificar_deadlocks()) {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("[DFS] DEADLOCK DETECTADO! Ciclo: ");
        for (int i = 0; i < ciclo_len; i++) {
            int idx = ciclo_nodos[i];
            int r = recurso_solicitado[idx];
            pantalla_imprimir("P");
            pantalla_imprimir_int(pids_registrados[idx]);
            pantalla_imprimir("->R");
            pantalla_imprimir_int(r);
            pantalla_imprimir("->");
        }
        pantalla_imprimir("P");
        pantalla_imprimir_int(pids_registrados[ciclo_nodos[0]]);
        pantalla_imprimir("\n");
        pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
        pantalla_imprimir("Coffman (4/4): Excl. Mutua + Retencion/Espera + No Apropiacion + Ciclo\n");

        /* Fase 4: Recuperacion por expropiacion controlada del recurso de cierre */
        int victima = ciclo_nodos[ciclo_len - 1];
        int r_expropiado = -1;
        for (int r = 0; r < MAX_REC_DL; r++) {
            if (dueno_recurso[r] == victima) {
                r_expropiado = r;
                dueno_recurso[r] = -1;
                break;
            }
        }
        for (int i = 0; i < num_procesos; i++) {
            recurso_solicitado[i] = -1;
            proceso_cambiar_estado(pids_registrados[i], ESTADO_LISTO, -1);
        }

        pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
        pantalla_imprimir("[Recuperacion] Expropiado R");
        pantalla_imprimir_int(r_expropiado);
        pantalla_imprimir(" de P");
        pantalla_imprimir_int(pids_registrados[victima]);
        pantalla_imprimir(" -> Ciclo roto, procesos en LISTO.\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    }

    /* Liberar PCBs temporales de la demo para no llenar la tabla ni alterar sched */
    for (int i = 0; i < num_procesos; i++) {
        if (creados_demo[i]) {
            liberar_proceso_temporal(pids_registrados[i]);
        }
        pids_registrados[i] = -1;
    }
}

/*
 * Algoritmo de seguridad del Banquero (Dijkstra), complejidad O(m * n^2).
 * Retorna 1 si existe secuencia segura (guardada en secuencia_salida), 0 si es inseguro.
 */
static int banquero_es_estado_seguro(
    int n_proc,
    int m_rec,
    int alloc[][3],
    int max[][3],
    int avail[],
    int secuencia_salida[]
) {
    int work[3];
    int finish[4];
    int need[4][3];

    for (int j = 0; j < m_rec; j++) work[j] = avail[j];
    for (int i = 0; i < n_proc; i++) {
        finish[i] = 0;
        for (int j = 0; j < m_rec; j++) {
            need[i][j] = max[i][j] - alloc[i][j];
        }
    }

    int completados = 0;
    while (completados < n_proc) {
        int progreso = 0;
        for (int i = 0; i < n_proc; i++) {
            if (finish[i]) continue;

            int puede = 1;
            for (int j = 0; j < m_rec; j++) {
                if (need[i][j] > work[j]) {
                    puede = 0;
                    break;
                }
            }
            if (puede) {
                for (int j = 0; j < m_rec; j++) {
                    work[j] += alloc[i][j];
                }
                finish[i] = 1;
                secuencia_salida[completados++] = i;
                progreso = 1;
            }
        }
        if (!progreso) {
            return 0; /* Estado inseguro: ningun proceso pendiente puede terminar */
        }
    }
    return 1;
}

void deadlocks_demostrar_banquero(void) {
    int alloc[4][3] = {
        {0, 1, 0}, /* P0 */
        {2, 0, 0}, /* P1 */
        {3, 0, 2}, /* P2 */
        {2, 1, 1}  /* P3 */
    };
    int max[4][3] = {
        {7, 5, 3}, /* P0 */
        {3, 2, 2}, /* P1 */
        {9, 0, 2}, /* P2 */
        {2, 2, 2}  /* P3 */
    };
    int avail[3] = {3, 3, 2};
    int secuencia[4];

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("=== EVITACION DE DEADLOCKS: ALGORITMO DEL BANQUERO ===\n");
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("PROC  ALLOC(A,B,C)  MAX(A,B,C)  NEED(A,B,C)\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    for (int i = 0; i < 4; i++) {
        pantalla_imprimir("P");
        pantalla_imprimir_int(i);
        pantalla_imprimir("    ");
        pantalla_imprimir_int(alloc[i][0]); pantalla_imprimir(",");
        pantalla_imprimir_int(alloc[i][1]); pantalla_imprimir(",");
        pantalla_imprimir_int(alloc[i][2]); pantalla_imprimir("         ");
        pantalla_imprimir_int(max[i][0]); pantalla_imprimir(",");
        pantalla_imprimir_int(max[i][1]); pantalla_imprimir(",");
        pantalla_imprimir_int(max[i][2]); pantalla_imprimir("       ");
        pantalla_imprimir_int(max[i][0] - alloc[i][0]); pantalla_imprimir(",");
        pantalla_imprimir_int(max[i][1] - alloc[i][1]); pantalla_imprimir(",");
        pantalla_imprimir_int(max[i][2] - alloc[i][2]); pantalla_imprimir("\n");
    }

    pantalla_imprimir("Available = (");
    pantalla_imprimir_int(avail[0]); pantalla_imprimir(",");
    pantalla_imprimir_int(avail[1]); pantalla_imprimir(",");
    pantalla_imprimir_int(avail[2]); pantalla_imprimir(")\n");

    if (banquero_es_estado_seguro(4, 3, alloc, max, avail, secuencia)) {
        pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
        pantalla_imprimir("[Banquero] ESTADO SEGURO. Secuencia: <");
        for (int i = 0; i < 4; i++) {
            pantalla_imprimir("P");
            pantalla_imprimir_int(secuencia[i]);
            if (i < 3) pantalla_imprimir(" -> ");
        }
        pantalla_imprimir(">\n");
    }

    /* Prueba preventiva: P0 solicita (3, 3, 0) -> dejaria Available=(0,0,2), estado inseguro */
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("Prueba solicitud P0 pide (3,3,0): ");
    alloc[0][0] += 3; alloc[0][1] += 3;
    avail[0] -= 3;    avail[1] -= 3;
    if (banquero_es_estado_seguro(4, 3, alloc, max, avail, secuencia)) {
        pantalla_imprimir("Concedida.\n");
    } else {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("DENEGADA (Estado Inseguro evitado).\n");
    }
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
}
