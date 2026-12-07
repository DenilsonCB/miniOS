#include "vfs.h"
#include "../kernel/pantalla.h"
#include "../kernel/timer.h"

#define MAX_ARCHIVOS  16
#define MAX_NOMBRE    32
#define MAX_CONTENIDO 256

typedef struct {
    int inodo_id;                   /* Identificador unico de inodo */
    char permisos[5];               /* Permisos basicos (ej. "rw-r") */
    uint32_t tick_creacion;         /* Marca temporal en ticks del PIT */
    char nombre[MAX_NOMBRE];        /* Nombre del archivo */
    char contenido[MAX_CONTENIDO];  /* Bloque de datos en RAM */
    int en_uso;                     /* 0 = inodo libre, 1 = ocupado */
    int tamano;                     /* Bytes efectivos escritos */
} archivo_t;

static archivo_t ramdisk[MAX_ARCHIVOS];
static int siguiente_inodo = 100;

void vfs_inicializar(void) {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        ramdisk[i].en_uso = 0;
        ramdisk[i].tamano = 0;
        ramdisk[i].inodo_id = 0;
        ramdisk[i].tick_creacion = 0;
    }
    siguiente_inodo = 100;

    vfs_crear_archivo("readme.txt");
    vfs_escribir_archivo("readme.txt", "Bienvenido a miniOS. Escribe help para ver los comandos.");
}

static void vfs_normalizar_nombre(const char* origen, char* destino) {
    kstrcpy(destino, origen, MAX_NOMBRE);
}

int vfs_crear_archivo(const char* nombre) {
    char nom[MAX_NOMBRE];
    vfs_normalizar_nombre(nombre, nom);
    if (nom[0] == '\0') {
        return -1;
    }
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nom) == 0) {
            return -1; /* Ya existe */
        }
    }
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (!ramdisk[i].en_uso) {
            ramdisk[i].en_uso = 1;
            ramdisk[i].inodo_id = siguiente_inodo++;
            kstrcpy(ramdisk[i].permisos, "rw-r", 5);
            ramdisk[i].tick_creacion = timer_obtener_ticks();
            ramdisk[i].tamano = 0;
            ramdisk[i].contenido[0] = '\0';
            kstrcpy(ramdisk[i].nombre, nom, MAX_NOMBRE);
            return 0;
        }
    }
    return -1; /* RAMDisk sin inodos libres */
}

int vfs_escribir_archivo(const char* nombre, const char* contenido) {
    char nom[MAX_NOMBRE];
    vfs_normalizar_nombre(nombre, nom);
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nom) == 0) {
            kstrcpy(ramdisk[i].contenido, contenido, MAX_CONTENIDO);
            ramdisk[i].tamano = kstrlen(ramdisk[i].contenido);
            return 0;
        }
    }
    return -1;
}

int vfs_leer_archivo(const char* nombre) {
    char nom[MAX_NOMBRE];
    vfs_normalizar_nombre(nombre, nom);
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nom) == 0) {
            if (ramdisk[i].tamano == 0) {
                pantalla_imprimir("(archivo vacio)\n");
            } else {
                pantalla_imprimir(ramdisk[i].contenido);
                pantalla_imprimir("\n");
            }
            return 0;
        }
    }
    return -1;
}

int vfs_eliminar_archivo(const char* nombre) {
    char nom[MAX_NOMBRE];
    vfs_normalizar_nombre(nombre, nom);
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nom) == 0) {
            ramdisk[i].en_uso = 0;
            ramdisk[i].tamano = 0;
            ramdisk[i].contenido[0] = '\0';
            ramdisk[i].nombre[0] = '\0';
            return 0;
        }
    }
    return -1;
}

void vfs_listar_archivos(void) {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("INODO  PERM  TAMANO    TICKS   NOMBRE\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    int total = 0;
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso) {
            pantalla_imprimir_int_col(ramdisk[i].inodo_id, 7);
            pantalla_imprimir_col(ramdisk[i].permisos, 6);

            char tam_buf[16];
            kitoa(ramdisk[i].tamano, tam_buf);
            pantalla_imprimir(tam_buf);
            pantalla_imprimir(" B");
            int pad = 8 - (kstrlen(tam_buf) + 2);
            for (int s = 0; s < pad; s++) pantalla_imprimir_char(' ');
            pantalla_imprimir("  ");

            pantalla_imprimir_int_col((int)ramdisk[i].tick_creacion, 8);
            pantalla_imprimir(ramdisk[i].nombre);
            pantalla_imprimir("\n");
            total++;
        }
    }

    if (total == 0) {
        pantalla_imprimir("(sin archivos en RAMDisk)\n");
    }
}

void vfs_estadisticas(void) {
    int inodos_usados = 0;
    int bytes_usados = 0;
    const int cap_total = MAX_ARCHIVOS * MAX_CONTENIDO;

    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso) {
            inodos_usados++;
            bytes_usados += ramdisk[i].tamano;
        }
    }

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("Uso del Sistema de Archivos Virtual (VFS / RAMDisk):\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
    pantalla_imprimir("  Inodos    : ");
    pantalla_imprimir_int(inodos_usados);
    pantalla_imprimir(" usados / ");
    pantalla_imprimir_int(MAX_ARCHIVOS - inodos_usados);
    pantalla_imprimir(" libres (total=");
    pantalla_imprimir_int(MAX_ARCHIVOS);
    pantalla_imprimir(")\n");

    pantalla_imprimir("  Capacidad : ");
    pantalla_imprimir_int(bytes_usados);
    pantalla_imprimir(" B usados / ");
    pantalla_imprimir_int(cap_total - bytes_usados);
    pantalla_imprimir(" B libres (total=");
    pantalla_imprimir_int(cap_total);
    pantalla_imprimir(" B)\n");
}
