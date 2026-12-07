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

// Función auxiliar para comparar cadenas (duplicada para independencia del módulo)
static int vfs_comparar(const char* a, const char* b) {
    while (*a && (*a == *b)) { a++; b++; }
    return *(const unsigned char*)a - *(const unsigned char*)b;
}

// Función auxiliar para copiar cadenas
static void vfs_copiar(char* destino, const char* origen, int max) {
    int i = 0;
    while (origen[i] != '\0' && i < max - 1) {
        destino[i] = origen[i];
        i++;
    }
    destino[i] = '\0';
}

// Función auxiliar para obtener la longitud de una cadena
static int vfs_longitud(const char* s) {
    int len = 0;
    while (s[len] != '\0') len++;
    return len;
}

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
        if (ramdisk[i].en_uso && vfs_comparar(ramdisk[i].nombre, nombre) == 0) {
            return -1; // Ya existe
        }
    }

    // Buscar un slot libre en el RAMDisk
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (!ramdisk[i].en_uso) {
            ramdisk[i].en_uso = 1;
            ramdisk[i].tamano = 0;
            ramdisk[i].contenido[0] = '\0';
            vfs_copiar(ramdisk[i].nombre, nombre, MAX_NOMBRE);
            return 0;
        }
    }
    return -1; // RAMDisk lleno
}

int vfs_escribir_archivo(const char* nombre, const char* contenido) {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && vfs_comparar(ramdisk[i].nombre, nombre) == 0) {
            vfs_copiar(ramdisk[i].contenido, contenido, MAX_CONTENIDO);
            ramdisk[i].tamano = vfs_longitud(ramdisk[i].contenido);
            return 0;
        }
    }
    return -1; // No encontrado
}

int vfs_leer_archivo(const char* nombre) {
    for (int i = 0; i < MAX_ARCHIVOS; i++) {
        if (ramdisk[i].en_uso && vfs_comparar(ramdisk[i].nombre, nombre) == 0) {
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
            int espacios = 22 - vfs_longitud(ramdisk[i].nombre);
            for (int s = 0; s < espacios; s++) pantalla_imprimir(" ");

            // Convertir tamaño a texto
            char tam_str[8];
            int tam = ramdisk[i].tamano;
            int pos = 0;
            if (tam == 0) {
                tam_str[pos++] = '0';
            } else {
                char temp[4];
                int tpos = 0;
                while (tam > 0 && tpos < 3) {
                    temp[tpos++] = (tam % 10) + '0';
                    tam /= 10;
                }
                for (int j = tpos - 1; j >= 0; j--) {
                    tam_str[pos++] = temp[j];
                }
            }
            tam_str[pos] = '\0';
            pantalla_imprimir(tam_str);
            pantalla_imprimir(" bytes\n");
            total++;
        }
    }

    if (total == 0) {
        pantalla_imprimir("(sin archivos)\n");
    }
}