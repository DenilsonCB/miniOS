#include "semaforo.h"
#include "planificador.h"

static semaforo_t tabla_semaforos[MAX_SEMAFOROS];

void semaforos_inicializar(void) {
    for (int i = 0; i < MAX_SEMAFOROS; i++) {
        tabla_semaforos[i].id = i;
        kstrcpy(tabla_semaforos[i].nombre, "sem", 16);
        tabla_semaforos[i].valor = 1;
        tabla_semaforos[i].pid_dueno = -1;
        tabla_semaforos[i].cantidad_espera = 0;
        for (int j = 0; j < MAX_COLA_SEM; j++) {
            tabla_semaforos[i].cola_espera[j] = -1;
        }
    }
}

int semaforo_configurar(int id, const char* nombre, int valor_inicial) {
    if (id < 0 || id >= MAX_SEMAFOROS || valor_inicial < 0) {
        return -1;
    }
    tabla_semaforos[id].id = id;
    kstrcpy(tabla_semaforos[id].nombre, nombre, 16);
    tabla_semaforos[id].valor = valor_inicial;
    tabla_semaforos[id].pid_dueno = -1;
    tabla_semaforos[id].cantidad_espera = 0;
    for (int j = 0; j < MAX_COLA_SEM; j++) {
        tabla_semaforos[id].cola_espera[j] = -1;
    }
    return 0;
}

/* Operacion P() / wait(): decrementa S si hay cupo; en caso contrario bloquea al invocador */
int semaforo_wait(int id, int pid) {
    if (id < 0 || id >= MAX_SEMAFOROS) {
        return 0;
    }
    semaforo_t* s = &tabla_semaforos[id];

    if (s->valor > 0) {
        s->valor--;
        s->pid_dueno = pid;
        return 1; /* Adquirido sin bloqueo */
    }

    /* Sin cupos disponibles: encolar en espera FIFO y marcar PCB como BLOQUEADO */
    if (s->cantidad_espera >= MAX_COLA_SEM) {
        return -1; /* Cola llena: evitar bloquear sin posibilidad de wakeup */
    }
    s->cola_espera[s->cantidad_espera++] = pid;
    proceso_cambiar_estado(pid, ESTADO_BLOQUEADO, id);
    return 0; /* Bloqueado */
}

/* Operacion V() / signal(): despierta al primero en cola FIFO o incrementa el contador S */
int semaforo_signal(int id) {
    if (id < 0 || id >= MAX_SEMAFOROS) {
        return -1;
    }
    semaforo_t* s = &tabla_semaforos[id];

    if (s->cantidad_espera > 0) {
        int pid_despertado = s->cola_espera[0];
        for (int i = 1; i < s->cantidad_espera; i++) {
            s->cola_espera[i - 1] = s->cola_espera[i];
        }
        s->cantidad_espera--;
        s->pid_dueno = pid_despertado;
        proceso_cambiar_estado(pid_despertado, ESTADO_LISTO, -1);
        return pid_despertado;
    }

    s->valor++;
    s->pid_dueno = -1;
    return 0;
}

int semaforo_obtener_valor(int id) {
    if (id < 0 || id >= MAX_SEMAFOROS) {
        return -1;
    }
    return tabla_semaforos[id].valor;
}

int semaforo_adquirir(int recurso_id, int pid) {
    return semaforo_wait(recurso_id, pid);
}

void semaforo_liberar(int recurso_id) {
    semaforo_signal(recurso_id);
}
