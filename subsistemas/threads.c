#include "threads.h"
#include "semaforo.h"
#include "../kernel/pantalla.h"

static tcb_t tabla_threads[MAX_THREADS];
static int contador_tid = 1;

/* Variables globales compartidas entre hilos del mismo proceso padre */
static int contador_compartido = 0;
static int buffer_pc[4];

void threads_inicializar(void) {
    for (int i = 0; i < MAX_THREADS; i++) {
        tabla_threads[i].tid = 0;
        tabla_threads[i].estado = ESTADO_TERMINADO;
        tabla_threads[i].ptr_memoria_compartida = (int*)0;
    }
    contador_tid = 1;
    contador_compartido = 0;

    /* Registrar dos hilos base pertenecientes al proceso Shell (PID 1) */
    thread_crear(1, "worker-A", &contador_compartido);
    thread_crear(1, "worker-B", &contador_compartido);
}

int thread_crear(int pid_padre, const char* nombre, int* var_compartida) {
    for (int i = 0; i < MAX_THREADS; i++) {
        if (tabla_threads[i].tid == 0 || tabla_threads[i].estado == ESTADO_TERMINADO) {
            tabla_threads[i].tid = contador_tid++;
            tabla_threads[i].pid_padre = pid_padre;
            kstrcpy(tabla_threads[i].nombre, nombre, 16);
            tabla_threads[i].estado = ESTADO_LISTO;
            tabla_threads[i].pasos_ejecutados = 0;
            tabla_threads[i].ptr_memoria_compartida = var_compartida;
            return tabla_threads[i].tid;
        }
    }
    return -1;
}

void threads_listar(void) {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("TID  PID_PADRE  NOMBRE        MEM_COMPARTIDA  PASOS  ESTADO\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    for (int i = 0; i < MAX_THREADS; i++) {
        if (tabla_threads[i].tid == 0) {
            continue;
        }
        tcb_t* t = &tabla_threads[i];
        pantalla_imprimir_int_col(t->tid, 5);
        pantalla_imprimir_int_col(t->pid_padre, 11);
        pantalla_imprimir_col(t->nombre, 14);
        pantalla_imprimir_hex((uint32_t)t->ptr_memoria_compartida);
        pantalla_imprimir("      ");
        pantalla_imprimir_int_col((int)t->pasos_ejecutados, 7);

        if (t->estado == ESTADO_LISTO) pantalla_imprimir("LISTO\n");
        else if (t->estado == ESTADO_EJECUTANDO) pantalla_imprimir("EJECUTANDO\n");
        else if (t->estado == ESTADO_BLOQUEADO) pantalla_imprimir("BLOQUEADO\n");
        else pantalla_imprimir("TERMINADO\n");
    }
    pantalla_imprimir("Valor actual de contador_compartido = ");
    pantalla_imprimir_int(contador_compartido);
    pantalla_imprimir("\n");
}

/*
 * Demuestra por que 'contador++' no es atomico (LOAD -> ADD -> STORE):
 * - Sin Mutex: el cambio de turno entre LOAD y STORE provoca perdida de actualizaciones.
 * - Con Mutex: la seccion critica garantiza exclusion mutua y valor final exacto (6/6).
 */
void threads_demo_condicion_carrera(int usar_mutex) {
    contador_compartido = 0;
    semaforo_configurar(0, "mutex_cnt", 1);

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    if (usar_mutex) {
        pantalla_imprimir("=== THREADS: SECCION CRITICA PROTEGIDA CON MUTEX ===\n");
    } else {
        pantalla_imprimir("=== THREADS: CONDICION DE CARRERA (SIN MUTEX) ===\n");
    }
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("2 hilos (Hilo-A, Hilo-B) x 3 incrementos c/u | Esperado = 6\n");

    for (int iter = 1; iter <= 3; iter++) {
        if (!usar_mutex) {
            /* Intercalado sin exclusion mutua: ambos leen el mismo valor antes de guardar */
            int reg_a = contador_compartido; /* LOAD Hilo-A */
            int reg_b = contador_compartido; /* Cambio de turno -> LOAD Hilo-B */
            reg_a = reg_a + 1;               /* ADD Hilo-A */
            contador_compartido = reg_a;     /* STORE Hilo-A */
            reg_b = reg_b + 1;               /* ADD Hilo-B (sobre base obsoleta!) */
            contador_compartido = reg_b;     /* STORE Hilo-B (sobrescribe a Hilo-A) */

            tabla_threads[0].pasos_ejecutados++;
            tabla_threads[1].pasos_ejecutados++;

            pantalla_imprimir("  Iter ");
            pantalla_imprimir_int(iter);
            pantalla_imprimir(": A(LOAD->");
            pantalla_imprimir_int(reg_a - 1);
            pantalla_imprimir(") B(LOAD->");
            pantalla_imprimir_int(reg_b - 1);
            pantalla_imprimir(") ambos guardan ");
            pantalla_imprimir_int(contador_compartido);
            pantalla_imprimir(" [Lost Update]\n");
        } else {
            /* Hilo-A entra con wait(mutex), ejecuta LOAD/ADD/STORE y hace signal(mutex) */
            semaforo_wait(0, 101);
            int reg_a = contador_compartido;
            /* Intento concurrente de Hilo-B mientras mutex=0 -> se bloquea */
            int b_entro = semaforo_wait(0, 102);
            reg_a = reg_a + 1;
            contador_compartido = reg_a;
            tabla_threads[0].pasos_ejecutados++;
            semaforo_signal(0); /* Despierta a Hilo-B y le cede el mutex */

            /* Hilo-B ejecuta su seccion critica ya viendo el valor actualizado */
            int reg_b = contador_compartido;
            reg_b = reg_b + 1;
            contador_compartido = reg_b;
            tabla_threads[1].pasos_ejecutados++;
            semaforo_signal(0);

            pantalla_imprimir("  Iter ");
            pantalla_imprimir_int(iter);
            pantalla_imprimir(": A lock->");
            pantalla_imprimir_int(reg_a);
            pantalla_imprimir(b_entro ? " | B entro" : " | B bloqueo(wait)->desperto->");
            pantalla_imprimir_int(reg_b);
            pantalla_imprimir(" [Atomico]\n");
        }
    }

    if (contador_compartido == 6) {
        pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Resultado final: contador = 6 / 6 (CONSISTENTE CON MUTEX)\n");
    } else {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Resultado final: contador = ");
        pantalla_imprimir_int(contador_compartido);
        pantalla_imprimir(" / 6 (INCONSISTENTE: 3 actualizaciones perdidas)\n");
    }
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
}

/*
 * Problema clasico Productor-Consumidor sobre buffer circular acotado (N = 4).
 * Semaforos:
 *   SEM_MUTEX  (id 1) = 1 -> Exclusion mutua sobre el buffer
 *   SEM_VACIOS (id 2) = 4 -> Espacios libres disponibles para producir
 *   SEM_LLENOS (id 3) = 0 -> Elementos listos para consumir
 */
void threads_demo_productor_consumidor(void) {
    const int SEM_MUTEX = 1;
    const int SEM_VACIOS = 2;
    const int SEM_LLENOS = 3;
    int in = 0, out = 0;

    semaforo_configurar(SEM_MUTEX, "mutex_pc", 1);
    semaforo_configurar(SEM_VACIOS, "vacios", 4);
    semaforo_configurar(SEM_LLENOS, "llenos", 0);

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("=== PRODUCTOR-CONSUMIDOR (Buffer=4, 3 Semaforos) ===\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    for (int item = 10; item <= 40; item += 10) {
        /* Productor: wait(vacios) -> wait(mutex) -> insertar -> signal(mutex) -> signal(llenos) */
        semaforo_wait(SEM_VACIOS, 201);
        semaforo_wait(SEM_MUTEX, 201);
        buffer_pc[in] = item;
        int pos_p = in;
        in = (in + 1) % 4;
        semaforo_signal(SEM_MUTEX);
        semaforo_signal(SEM_LLENOS);

        pantalla_imprimir("  [Productor ] +item ");
        pantalla_imprimir_int(item);
        pantalla_imprimir(" en slot[");
        pantalla_imprimir_int(pos_p);
        pantalla_imprimir("] | vacios=");
        pantalla_imprimir_int(semaforo_obtener_valor(SEM_VACIOS));
        pantalla_imprimir(" llenos=");
        pantalla_imprimir_int(semaforo_obtener_valor(SEM_LLENOS));
        pantalla_imprimir("\n");

        /* Consumidor cada 2 items para mostrar acumulacion y vaciado del buffer */
        if (item == 20 || item == 40) {
            for (int c = 0; c < 2; c++) {
                semaforo_wait(SEM_LLENOS, 202);
                semaforo_wait(SEM_MUTEX, 202);
                int dato = buffer_pc[out];
                int pos_c = out;
                out = (out + 1) % 4;
                semaforo_signal(SEM_MUTEX);
                semaforo_signal(SEM_VACIOS);

                pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
                pantalla_imprimir("  [Consumidor] -item ");
                pantalla_imprimir_int(dato);
                pantalla_imprimir(" de slot[");
                pantalla_imprimir_int(pos_c);
                pantalla_imprimir("] | vacios=");
                pantalla_imprimir_int(semaforo_obtener_valor(SEM_VACIOS));
                pantalla_imprimir(" llenos=");
                pantalla_imprimir_int(semaforo_obtener_valor(SEM_LLENOS));
                pantalla_imprimir("\n");
                pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
            }
        }
    }
    pantalla_imprimir("Sincronizacion completada: 4 producidos, 4 consumidos, 0 desbordes.\n");
}
