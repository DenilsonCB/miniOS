#ifndef VFS_H
#define VFS_H

#include "../kernel/pantalla.h"

// Inicializa el sistema de archivos virtual en memoria (RAMDisk)
void vfs_inicializar();

// Crea un archivo vacío con el nombre dado. Retorna 0 si tuvo éxito, -1 si falló.
int vfs_crear_archivo(const char* nombre);

// Escribe contenido en un archivo existente. Retorna 0 si tuvo éxito, -1 si no existe.
int vfs_escribir_archivo(const char* nombre, const char* contenido);

// Imprime el contenido de un archivo en la pantalla. Retorna 0 si tuvo éxito, -1 si no existe.
int vfs_leer_archivo(const char* nombre);

// Lista todos los archivos almacenados en el RAMDisk
void vfs_listar_archivos();

#endif
