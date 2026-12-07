#ifndef VFS_H
#define VFS_H

#include "../kernel/klibc.h"

/*
 * vfs.h - Sistema de Archivos Virtual (VFS) sobre RAMDisk con tabla de inodos.
 * Almacena hasta 16 archivos en memoria volatil con metadatos (inodo, permisos,
 * marca temporal en ticks del PIT y tamano en bytes).
 */

void vfs_inicializar(void);
int  vfs_crear_archivo(const char* nombre);
int  vfs_escribir_archivo(const char* nombre, const char* contenido);
int  vfs_leer_archivo(const char* nombre);
int  vfs_eliminar_archivo(const char* nombre);
void vfs_listar_archivos(void);
void vfs_estadisticas(void);

#endif
