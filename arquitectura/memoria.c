#include "memoria.h"

/* 
 * El hardware de x86 requiere que estas estructuras estén alineadas 
 * en bloques de 4KB (4096 bytes). GCC nos permite forzar esto con __attribute__
 */
uint32_t directorio_paginas[1024] __attribute__((aligned(4096)));
uint32_t primera_tabla_paginas[1024] __attribute__((aligned(4096)));

void inicializar_paginacion() {
    // 1. Llenar el directorio de páginas con 0s y marcar todo como "No Presente" (Bit 1 encendido para Read/Write)
    for (int i = 0; i < 1024; i++) {
        directorio_paginas[i] = 0x00000002;
    }

    // 2. Configurar la primera tabla de páginas (Mapearemos los primeros 4 MB de la RAM)
    // Hacemos "Identity Mapping" (Dirección Virtual = Dirección Física) para que nuestro 
    // propio Kernel y la pantalla VGA sigan funcionando sin crashear.
    for (int i = 0; i < 1024; i++) {
        // Calculamos la dirección física: índice * 4096 bytes (0x1000)
        // Bit 0: Presente (1), Bit 1: Lectura/Escritura (1). Total = 3
        primera_tabla_paginas[i] = (i * 0x1000) | 3;
    }

    // 3. Colocar nuestra tabla terminada en la primera entrada del Directorio
    directorio_paginas[0] = ((uint32_t)primera_tabla_paginas) | 3;

    // 4. Magia Negra (Assembler en línea): Cargar el directorio en CR3 y encender la Unidad de Paginación (CR0)
    __asm__ __volatile__(
        "mov %0, %%cr3\n\t"         // Poner la dirección del directorio en el registro CR3
        "mov %%cr0, %%eax\n\t"      // Leer el registro de control principal CR0
        "or $0x80000000, %%eax\n\t" // Encender el Bit 31 (PG - Paging Enable)
        "mov %%eax, %%cr0"          // Guardar el cambio, activando la paginación de memoria
        : /* No hay salidas de C */
        : "r" (directorio_paginas)  // Entrada: Puntero a nuestro arreglo
        : "eax"                     // Avisar a GCC que modificamos el registro EAX
    );
}
