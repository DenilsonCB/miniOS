#ifndef MEMORIA_H
#define MEMORIA_H

#include "../kernel/klibc.h"

/*
 * memoria.h - Gestion de Memoria Fisica (PMM por Bitmap) y Paginacion x86 (32-bits).
 * Mapea 16 MB de RAM fisica en 4096 marcos de 4 KB mediante 1 Directorio de Paginas
 * y 4 Tablas de Paginas activadas por hardware en los registros CR3 y CR0 (bit PG).
 */

#define TAM_PAGINA         4096U
#define TABLAS_MAPEADAS    4U
#define TOTAL_MARCOS       (TABLAS_MAPEADAS * 1024U) /* 4096 marcos = 16 MB */

void     inicializar_paginacion(void);
int      memoria_asignar_marcos(int cantidad);
int      memoria_liberar_marco(int marco);
void*    kmalloc(uint32_t bytes);
uint32_t memoria_marcos_libres(void);
void     memoria_mostrar_estado(void);
void     memoria_traducir_virtual(uint32_t vaddr);

#endif
