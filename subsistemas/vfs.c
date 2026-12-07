#include "vfs.h"

#define MAX_ARCHIVOS    16
#define MAX_NOMBRE      32
#define MAX_CONTENIDO   256

// Estructura que representa un archivo dentro de nuestro RAMDisk
typedef struct {
    char nombre[MAX_NOMBRE];        // Nombre del archivo (ej. "notas.txt")
    char contenido[MAX_CONTENIDO];  // Datos almacenados en el archivo
    int en_uso;                     // 0 = Slot libre, 1 = Archivo válido
    int tamano;                     // Cantidad de bytes escritos en el contenido
} archivo_t;

// El RAMDisk: un arreglo estático que simula el almacenamiento en disco
static archivo_t ramdisk[MAX_ARCHIVOS];

void vfs_inicializar() {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        ramdisk[i].en_uso = 0;
        ramdisk[i].tamano = 0;
    }

    // Crear un archivo de bienvenida para que el usuario lo descubra con 'cat'
    vfs_crear_archivo("readme.txt");
    vfs_escribir_archivo("readme.txt", "Bienvenido a miniOS. Escribe help para ver los comandos.");
}

int vfs_crear_archivo(const char* nombre) {
    // Verificar si ya existe un archivo con ese nombre
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nombre) == 0) {
            return -1; // Ya existe
        }
    }

    // Buscar un slot libre en el RAMDisk
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (!ramdisk[i].en_uso) {
            ramdisk[i].en_uso = 1;
            ramdisk[i].tamano = 0;
            ramdisk[i].contenido[0] = '\0';
            kstrcpy(ramdisk[i].nombre, nombre, MAX_NOMBRE);
            return 0;
        }
    }
    return -1; // RAMDisk lleno
}

int vfs_escribir_archivo(const char* nombre, const char* contenido) {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nombre) == 0) {
            kstrcpy(ramdisk[i].contenido, contenido, MAX_CONTENIDO);
            ramdisk[i].tamano = kstrlen(ramdisk[i].contenido);
            return 0;
        }
    }
    return -1; // No encontrado
}

int vfs_leer_archivo(const char* nombre) {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && kstrcmp(ramdisk[i].nombre, nombre) == 0) {
            if (ramdisk[i].tamano == 0) {
                pantalla_imprimir("(archivo vacio)\n");
            } else {
                pantalla_imprimir(ramdisk[i].contenido);
                pantalla_imprimir("\n");
            }
            return 0;
        }
    }
    return -1; // No encontrado
}

void vfs_listar_archivos() {
    pantalla_cambiar_color(COLOR_AMARILLO, COLOR_NEGRO);
    pantalla_imprimir("NOMBRE                TAMANO\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    int total = 0;
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso) {
            pantalla_imprimir(ramdisk[i].nombre);

            // Calcular espacios para alinear columnas
            int espacios = 22 - kstrlen(ramdisk[i].nombre);
            for (int s = 0; s < espacios; s++) pantalla_imprimir(" ");

            // Convertir tamaño a texto mediante kitoa
            char tam_str[12];
            kitoa(ramdisk[i].tamano, tam_str);
            pantalla_imprimir(tam_str);
            pantalla_imprimir(" bytes\n");
            total++;
        }
    }

    if (total == 0) {
        pantalla_imprimir("(sin archivos)\n");
    }
}