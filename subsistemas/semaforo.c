#include "semaforo.h"
#include "planificador.h" // Para conocer los estados de los procesos

#define MAX_RECURSOS 2

// Arreglo global de recursos del sistema
static semaforo_t recursos[MAX_RECURSOS];

void semaforos_inicializar() {
    for (int i = 0; i < MAX_RECURSOS; i++) {
        recursos[i].id = i;
        recursos[i].en_uso = 0;
        recursos[i].pid_dueno = -1;
        recursos[i].pid_esperando = -1;
    }
}

// Simula que un proceso intenta usar un recurso
int semaforo_adquirir(int recurso_id, int pid) {
    if (recurso_id < 0 || recurso_id >= MAX_RECURSOS) return 0;

    if (recursos[recurso_id].en_uso == 0) {
        // El recurso está libre, lo tomamos
        recursos[recurso_id].en_uso = 1;
        recursos[recurso_id].pid_dueno = pid;
        
        pantalla_imprimir("  -> [Exito] Proceso ");
        char pid_str[2] = {pid + '0', '\0'};
        pantalla_imprimir(pid_str);
        pantalla_imprimir(" adquirio el Recurso ");
        char res_str[2] = {recurso_id + '0', '\0'};
        pantalla_imprimir(res_str);
        pantalla_imprimir("\n");
        return 1;
    } else {
        // El recurso está ocupado, el proceso se bloquea
        recursos[recurso_id].pid_esperando = pid;
        
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("  -> [Bloqueo] Proceso ");
        char pid_str[2] = {pid + '0', '\0'};
        pantalla_imprimir(pid_str);
        pantalla_imprimir(" debe esperar. Recurso ");
        char res_str[2] = {recurso_id + '0', '\0'};
        pantalla_imprimir(res_str);
        pantalla_imprimir(" esta en uso.\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        return 0;
    }
}

// Simula la detección de ciclos de espera (Interbloqueo / Deadlock)
static void detectar_y_resolver_deadlock() {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("\n[SO] Ejecutando algoritmo de deteccion de Deadlocks...\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    // Lógica simplificada de detección de ciclo circular para la exposición
    int p1 = recursos[0].pid_dueno;
    int p2 = recursos[1].pid_dueno;

    if (p1 != -1 && p2 != -1 && recursos[0].pid_esperando == p2 && recursos[1].pid_esperando == p1) {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("[SO] PELIGRO: !DEADLOCK DETECTADO!\n");
        pantalla_imprimir("     El Proceso ");
        char p1_str[2] = {p1 + '0', '\0'}; pantalla_imprimir(p1_str);
        pantalla_imprimir(" tiene el Recurso 0 y espera el Recurso 1.\n");
        pantalla_imprimir("     El Proceso ");
        char p2_str[2] = {p2 + '0', '\0'}; pantalla_imprimir(p2_str);
        pantalla_imprimir(" tiene el Recurso 1 y espera el Recurso 0.\n");
        pantalla_imprimir("     Ambos estan atascados infinitamente.\n");
        
        pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
        pantalla_imprimir("[SO] Resolviendo: Forzando liberacion del Recurso 1...\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        
        recursos[1].en_uso = 0;
        recursos[1].pid_dueno = -1;
        recursos[1].pid_esperando = -1;
        
        pantalla_imprimir("[SO] Deadlock resuelto. El sistema puede continuar.\n");
    } else {
        pantalla_imprimir("[SO] Sistema sano. No hay deadlocks.\n");
    }
}

// Escenario interactivo paso a paso para la exposición
void demostrar_deadlock() {
    semaforos_inicializar();
    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("\n--- DEMOSTRACION DE SINCRONIZACION Y DEADLOCKS ---\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    pantalla_imprimir("Paso 1: Proceso 1 pide el Recurso 0 (Impresora)\n");
    semaforo_adquirir(0, 1);

    pantalla_imprimir("Paso 2: Proceso 2 pide el Recurso 1 (Disco Duro)\n");
    semaforo_adquirir(1, 2);

    pantalla_imprimir("Paso 3: Proceso 1 pide el Recurso 1 (Disco Duro)\n");
    semaforo_adquirir(1, 1); // Se bloqueará porque lo tiene P2

    pantalla_imprimir("Paso 4: Proceso 2 pide el Recurso 0 (Impresora)\n");
    semaforo_adquirir(0, 2); // Se bloqueará porque lo tiene P1
    
    // Se ha formado el ciclo fatal
    detectar_y_resolver_deadlock();
    pantalla_imprimir("--------------------------------------------------\n");
}
