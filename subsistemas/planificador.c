#include "planificador.h"

// Definimos un máximo de procesos simultáneos para simplificar la memoria
#define MAX_PROCESOS 10

// Nuestro "arreglo" de procesos (Simula la tabla de procesos del Kernel)
static pcb_t tabla_procesos[MAX_PROCESOS];
static int contador_pid = 1;
static int proceso_actual = -1; // -1 significa que la CPU está inactiva (Idle)

// Función manual para copiar cadenas (reemplazo de strcpy)
static void copiar_cadena(char* destino, const char* origen) {
    int i = 0;
    while (origen[i] != '\0' && i < 15) {
        destino[i] = origen[i];
        i++;
    }
    destino[i] = '\0';
}

// Inicializa la tabla vacía
void planificador_inicializar() {
    for (int i = 0; i < MAX_PROCESOS; i++) {
        tabla_procesos[i].pid = 0; // PID 0 significa que el slot está libre
    }
    
    // Crear el proceso inicial (La Shell)
    crear_proceso("shell");
}

// Crea un nuevo proceso y lo guarda en el primer espacio libre de la tabla
int crear_proceso(const char* nombre) {
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid == 0) { // Slot libre encontrado
            tabla_procesos[i].pid = contador_pid++;
            copiar_cadena(tabla_procesos[i].nombre, nombre);
            tabla_procesos[i].estado = ESTADO_LISTO;
            tabla_procesos[i].tiempo_cpu = 0;
            return tabla_procesos[i].pid;
        }
    }
    return -1; // No hay espacio
}

// Muestra en la pantalla la lista de procesos (Comando 'ps')
void listar_procesos() {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("PID   NOMBRE          ESTADO\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    
    for (int i = 0; i < MAX_PROCESOS; i++) {
        if (tabla_procesos[i].pid != 0) {
            // Imprimir PID
            char pid_str[4];
            pid_str[0] = (tabla_procesos[i].pid % 10) + '0'; // Truco simple para un dígito
            pid_str[1] = ' '; pid_str[2] = ' '; pid_str[3] = '\0';
            pantalla_imprimir(pid_str);
            
            // Imprimir Nombre
            pantalla_imprimir(tabla_procesos[i].nombre);
            pantalla_imprimir("           ");
            
            // Imprimir Estado
            if (tabla_procesos[i].estado == ESTADO_LISTO) pantalla_imprimir("LISTO\n");
            else if (tabla_procesos[i].estado == ESTADO_EJECUTANDO) pantalla_imprimir("EJECUTANDO\n");
            else if (tabla_procesos[i].estado == ESTADO_BLOQUEADO) pantalla_imprimir("BLOQUEADO\n");
            else if (tabla_procesos[i].estado == ESTADO_TERMINADO) pantalla_imprimir("TERMINADO\n");
        }
    }
}

// Simulación visual del algoritmo de planificación Round Robin
void simular_planificacion_round_robin() {
    // Si la CPU estaba ejecutando a alguien, lo devolvemos a "LISTO"
    if (proceso_actual != -1 && tabla_procesos[proceso_actual].estado == ESTADO_EJECUTANDO) {
        tabla_procesos[proceso_actual].estado = ESTADO_LISTO;
    }

    // Buscar el siguiente proceso "LISTO" (Simulación de cola circular)
    int intentos = 0;
    while (intentos < MAX_PROCESOS) {
        proceso_actual++;
        if (proceso_actual >= MAX_PROCESOS) proceso_actual = 0; // Dar la vuelta (Round Robin)

        if (tabla_procesos[proceso_actual].pid != 0 && tabla_procesos[proceso_actual].estado == ESTADO_LISTO) {
            // ¡Encontramos uno! Le damos la CPU
            tabla_procesos[proceso_actual].estado = ESTADO_EJECUTANDO;
            tabla_procesos[proceso_actual].tiempo_cpu++;
            
            // Mostrar visualmente qué proceso ganó la CPU
            pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
            pantalla_imprimir("[Scheduler] CPU asignada a: ");
            pantalla_imprimir(tabla_procesos[proceso_actual].nombre);
            pantalla_imprimir("\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
            return;
        }
        intentos++;
    }
}