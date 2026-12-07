#include "shell.h"
#include "../kernel/pantalla.h"
#include "../kernel/teclado.h"
#include "../subsistemas/planificador.h"
#include "../subsistemas/semaforo.h"
#include "../subsistemas/vfs.h"

// Implementación manual de comparación de cadenas (ya que no tenemos string.h)
static int comparar_cadenas(const char* str1, const char* str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(const unsigned char*)str1 - *(const unsigned char*)str2;
}

// Compara solo los primeros 'n' caracteres de dos cadenas
static int comparar_n(const char* str1, const char* str2, int n) {
    for (int i = 0; i < n; i++) {
        if (str1[i] != str2[i]) return 1;
        if (str1[i] == '\0') return 0;
    }
    return 0;
}

// Lógica para evaluar el comando ingresado
static void procesar_comando(const char* comando) {
    // Comando vacío (solo presionó Enter)
    if (comando[0] == '\0') {
        return;
    }
    
    if (comparar_cadenas(comando, "help") == 0) {
        pantalla_imprimir("Comandos disponibles:\n");
        pantalla_imprimir("  help     - Muestra esta lista de comandos\n");
        pantalla_imprimir("  clear    - Limpia la pantalla\n");
        pantalla_imprimir("  info     - Informacion del sistema\n");
        pantalla_imprimir("  mem      - Estado de la memoria (Paginacion)\n");
        pantalla_imprimir("  ps       - Lista de procesos activos\n");
        pantalla_imprimir("  run      - Crea un nuevo proceso\n");
        pantalla_imprimir("  rr       - Simula planificacion Round Robin\n");
        pantalla_imprimir("  deadlock - Demuestra un interbloqueo\n");
        pantalla_imprimir("  ls       - Lista archivos en el RAMDisk\n");
        pantalla_imprimir("  touch X  - Crea un archivo llamado X\n");
        pantalla_imprimir("  cat X    - Lee el contenido del archivo X\n");
        pantalla_imprimir("  write X contenido - Escribe en el archivo X\n");
    } 
    else if (comparar_cadenas(comando, "clear") == 0) {
        pantalla_limpiar();
    }
    else if (comparar_cadenas(comando, "info") == 0) {
        pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
        pantalla_imprimir("miniOS v1.0 - Proyecto de Sistemas Operativos\n");
        pantalla_imprimir("Desarrollado en C y Assembly (x86)\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    }
    else if (comparar_cadenas(comando, "mem") == 0) {
        pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Estado de la Memoria:\n");
        pantalla_imprimir("- Unidad MMU: Activada\n");
        pantalla_imprimir("- Paginacion: 4 MB mapeados (Identity Mapping)\n");
        pantalla_imprimir("- Paginas de 4 KB (1024 entradas en uso)\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    }
    else if (comparar_cadenas(comando, "ps") == 0) {
        listar_procesos();
    }
    else if (comparar_cadenas(comando, "run") == 0) {
        int nuevo_pid = crear_proceso("programa");
        if (nuevo_pid != -1) {
            pantalla_imprimir("Proceso creado con exito.\n");
        } else {
            pantalla_imprimir("Error: Limite de procesos alcanzado.\n");
        }
    }
    else if (comparar_cadenas(comando, "rr") == 0) {
        simular_planificacion_round_robin();
    }
    else if (comparar_cadenas(comando, "deadlock") == 0) {
        demostrar_deadlock();
    }
    else if (comparar_cadenas(comando, "ls") == 0) {
        vfs_listar_archivos();
    }
    else if (comparar_n(comando, "touch ", 6) == 0 && comando[6] != '\0') {
        // Extraer el nombre del archivo (todo después de "touch ")
        const char* nombre = &comando[6];
        if (vfs_crear_archivo(nombre) == 0) {
            pantalla_imprimir("Archivo creado: ");
            pantalla_imprimir(nombre);
            pantalla_imprimir("\n");
        } else {
            pantalla_imprimir("Error: El archivo ya existe o el disco esta lleno.\n");
        }
    }
    else if (comparar_n(comando, "cat ", 4) == 0 && comando[4] != '\0') {
        const char* nombre = &comando[4];
        if (vfs_leer_archivo(nombre) != 0) {
            pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
            pantalla_imprimir("Error: Archivo no encontrado.\n");
            pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        }
    }
    else if (comparar_n(comando, "write ", 6) == 0 && comando[6] != '\0') {
        // Formato: write nombre contenido
        // Buscar el primer espacio después de "write " para separar nombre de contenido
        const char* args = &comando[6];
        int sep = 0;
        while (args[sep] != ' ' && args[sep] != '\0') sep++;
        
        if (args[sep] == '\0') {
            pantalla_imprimir("Uso: write nombre contenido\n");
        } else {
            // Copiar el nombre del archivo temporalmente
            char nombre_temp[32];
            for (int i = 0; i < sep && i < 31; i++) nombre_temp[i] = args[i];
            nombre_temp[sep] = '\0';
            
            const char* contenido = &args[sep + 1];
            if (vfs_escribir_archivo(nombre_temp, contenido) == 0) {
                pantalla_imprimir("Escrito en: ");
                pantalla_imprimir(nombre_temp);
                pantalla_imprimir("\n");
            } else {
                pantalla_imprimir("Error: Archivo no encontrado. Crealo primero con touch.\n");
            }
        }
    }
    else {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("Error: Comando no reconocido. Escribe 'help'.\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    }
}

// Bucle principal de la consola de usuario
void iniciar_shell() {
    char buffer[256];
    int posicion = 0;

    pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
    pantalla_imprimir("\nIniciando interprete de comandos (Shell)...\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    while (1) {
        pantalla_cambiar_color(COLOR_AZUL_CLARO, COLOR_NEGRO);
        pantalla_imprimir("usuario@miniOS");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        pantalla_imprimir("> ");
        
        posicion = 0;

        // Bucle de lectura de línea
        while (1) {
            char c = teclado_obtener_tecla();

            if (c == '\n') { // Tecla Enter
                buffer[posicion] = '\0'; // Finalizar la cadena
                pantalla_imprimir_char('\n');
                break;
            } 
            else if (c == '\b') { // Tecla Backspace (Retroceso)
                if (posicion > 0) {
                    posicion--;
                    pantalla_imprimir_char('\b'); // Borrar en la GUI
                }
            } 
            else { // Carácter normal
                if (posicion < 255) { // Evitar desbordamiento de buffer
                    buffer[posicion] = c;
                    posicion++;
                    pantalla_imprimir_char(c); // Hacer eco en la pantalla
                }
            }
        }

        // Una vez presionó Enter, procesamos lo que haya en el buffer
        procesar_comando(buffer);
    }
}