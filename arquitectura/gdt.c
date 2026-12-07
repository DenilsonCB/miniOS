#include "gdt.h"

// Reservamos espacio para 3 entradas: Nulo, Código de Kernel, Datos de Kernel
struct gdt_entrada gdt[3];
struct gdt_puntero gp;

// Función externa definida en gdt_flush.asm
extern void gdt_flush(uint32_t direccion_puntero);

// Función auxiliar para construir un descriptor de segmento paso a paso
void configurar_puerta_gdt(int indice, uint32_t base, uint32_t limite, uint8_t acceso, uint8_t gran) {
    // Configuramos las direcciones base
    gdt[indice].base_inferior = (base & 0xFFFF);
    gdt[indice].base_media = (base >> 16) & 0xFF;
    gdt[indice].base_superior = (base >> 24) & 0xFF;

    // Configuramos los límites
    gdt[indice].limite_inferior = (limite & 0xFFFF);
    gdt[indice].granularidad = ((limite >> 16) & 0x0F);

    // Configuramos la granularidad y los permisos de acceso
    gdt[indice].granularidad |= (gran & 0xF0);
    gdt[indice].acceso = acceso;
}

void inicializar_gdt() {
    // 1. Configurar el descriptor GDTR de 48 bits (tamano de tabla - 1 y direccion base)
    gp.limite = (sizeof(struct gdt_entrada) * 3) - 1;
    gp.base = (uint32_t)&gdt;

    // 2. Descriptor 0: Siempre debe ser NULO (regla de x86)
    configurar_puerta_gdt(0, 0, 0, 0, 0);

    // 3. Descriptor 1: Segmento de CÓDIGO del Kernel
    // Base = 0, Limite = 4GB (0xFFFFFFFF)
    // Acceso = 0x9A (Presente, Ring 0, Código ejecutable)
    // Granularidad = 0xCF (Bloques de 4KB, 32-bits)
    configurar_puerta_gdt(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);

    // 4. Descriptor 2: Segmento de DATOS del Kernel
    // Exactamente igual al de código, pero Acceso = 0x92 (Datos legibles/escribibles)
    configurar_puerta_gdt(2, 0, 0xFFFFFFFF, 0x92, 0xCF);

    // 5. Instalar la GDT en la CPU (llamando al código en Ensamblador)
    gdt_flush((uint32_t)&gp);
}
