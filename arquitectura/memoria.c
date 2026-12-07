#include "memoria.h"
#include "../kernel/pantalla.h"

/* Simbolo exportado por boot/linker.ld que marca el fin de la imagen estatica del kernel */
extern uint8_t _kernel_end;

/* Estructuras hardware de paginacion x86: deben estar alineadas a limites de 4 KB */
static uint32_t directorio_paginas[1024] __attribute__((aligned(4096)));
static uint32_t tablas_paginas[TABLAS_MAPEADAS][1024] __attribute__((aligned(4096)));

/* Bitmap de marcos fisicos (PMM): 4096 bits = 128 enteros de 32 bits (1=ocupado, 0=libre) */
static uint32_t bitmap_marcos[TOTAL_MARCOS / 32U];
static uint32_t marcos_reservados_kernel = 0;
static uint32_t marcos_asignados_dinamicos = 0;

/* Pool simple para kmalloc apoyado en marcos asignados por el PMM */
static uint32_t heap_ptr_actual = 0;
static uint32_t heap_limite_actual = 0;

static void pmm_marcar_ocupado(uint32_t marco) {
    bitmap_marcos[marco / 32U] |= (1U << (marco % 32U));
}

static void pmm_marcar_libre(uint32_t marco) {
    bitmap_marcos[marco / 32U] &= ~(1U << (marco % 32U));
}

static int pmm_esta_ocupado(uint32_t marco) {
    return (bitmap_marcos[marco / 32U] & (1U << (marco % 32U))) != 0U;
}

static void pmm_inicializar(void) {
    kmemset(bitmap_marcos, 0, sizeof(bitmap_marcos));

    uint32_t fin_kernel = (uint32_t)&_kernel_end;
    uint32_t marcos_necesarios = (fin_kernel + TAM_PAGINA - 1U) / TAM_PAGINA;

    /* Como minimo protegemos el primer 1 MB (BIOS, VGA 0xB8000) mas la imagen del Kernel */
    if (marcos_necesarios < 256U) {
        marcos_necesarios = 256U;
    }
    if (marcos_necesarios > TOTAL_MARCOS) {
        marcos_necesarios = TOTAL_MARCOS;
    }

    marcos_reservados_kernel = marcos_necesarios;
    marcos_asignados_dinamicos = 0;

    for (uint32_t m = 0; m < marcos_reservados_kernel; m++) {
        pmm_marcar_ocupado(m);
    }
}

void inicializar_paginacion(void) {
    /* 1. Inicializar las 1024 entradas del Directorio como No Presentes (R/W=1, Present=0) */
    for (uint32_t i = 0; i < 1024U; i++) {
        directorio_paginas[i] = 0x00000002U;
    }

    /*
     * 2. Configurar Identity Mapping (Direccion Virtual == Direccion Fisica) para
     * los primeros 16 MB (4 tablas x 1024 paginas de 4 KB). Flags 0x3 = Present | RW.
     */
    for (uint32_t t = 0; t < TABLAS_MAPEADAS; t++) {
        for (uint32_t p = 0; p < 1024U; p++) {
            uint32_t dir_fisica = ((t * 1024U) + p) * TAM_PAGINA;
            tablas_paginas[t][p] = dir_fisica | 0x03U;
        }
        directorio_paginas[t] = ((uint32_t)tablas_paginas[t]) | 0x03U;
    }

    /* 3. Inicializar el gestor de marcos fisicos (PMM) antes de habilitar la MMU */
    pmm_inicializar();

    /*
     * 4. Activar paginacion por hardware x86:
     *    - Cargar la direccion base del Directorio de Paginas en el registro CR3.
     *    - Encender el bit 31 (PG - Paging Enable) en el registro de control CR0.
     */
    __asm__ __volatile__(
        "mov %0, %%cr3\n\t"
        "mov %%cr0, %%eax\n\t"
        "or $0x80000000, %%eax\n\t"
        "mov %%eax, %%cr0"
        :
        : "r"(directorio_paginas)
        : "eax"
    );
}

int memoria_asignar_marcos(int cantidad) {
    if (cantidad <= 0 || (uint32_t)cantidad > TOTAL_MARCOS) {
        return -1;
    }

    uint32_t consecutivos = 0;
    uint32_t inicio = marcos_reservados_kernel;

    for (uint32_t m = marcos_reservados_kernel; m < TOTAL_MARCOS; m++) {
        if (!pmm_esta_ocupado(m)) {
            if (consecutivos == 0U) {
                inicio = m;
            }
            consecutivos++;
            if (consecutivos == (uint32_t)cantidad) {
                for (uint32_t k = 0; k < (uint32_t)cantidad; k++) {
                    pmm_marcar_ocupado(inicio + k);
                }
                marcos_asignados_dinamicos += (uint32_t)cantidad;
                return (int)inicio;
            }
        } else {
            consecutivos = 0U;
        }
    }
    return -1;
}

int memoria_liberar_marco(int marco) {
    if (marco < 0 || (uint32_t)marco >= TOTAL_MARCOS) {
        return -1;
    }
    if ((uint32_t)marco < marcos_reservados_kernel) {
        return -2; /* Proteccion: no se pueden liberar marcos del Kernel o VGA */
    }
    if (!pmm_esta_ocupado((uint32_t)marco)) {
        return -3; /* Marco ya libre */
    }

    pmm_marcar_libre((uint32_t)marco);
    if (marcos_asignados_dinamicos > 0U) {
        marcos_asignados_dinamicos--;
    }
    return 0;
}

void* kmalloc(uint32_t bytes) {
    if (bytes == 0U) {
        return (void*)0;
    }
    /* Alinear peticion a multiplos de 16 bytes */
    uint32_t tam = (bytes + 15U) & ~15U;

    if (heap_ptr_actual + tam > heap_limite_actual) {
        int marcos_req = (int)((tam + TAM_PAGINA - 1U) / TAM_PAGINA);
        int base = memoria_asignar_marcos(marcos_req);
        if (base < 0) {
            return (void*)0;
        }
        heap_ptr_actual = (uint32_t)base * TAM_PAGINA;
        heap_limite_actual = heap_ptr_actual + ((uint32_t)marcos_req * TAM_PAGINA);
    }

    void* ptr = (void*)heap_ptr_actual;
    heap_ptr_actual += tam;
    return ptr;
}

uint32_t memoria_marcos_libres(void) {
    return TOTAL_MARCOS - marcos_reservados_kernel - marcos_asignados_dinamicos;
}

void memoria_mostrar_estado(void) {
    uint32_t libres = memoria_marcos_libres();
    uint32_t usados = marcos_reservados_kernel + marcos_asignados_dinamicos;

    pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
    pantalla_imprimir("Estado de Memoria Fisica (PMM) y Paginacion x86:\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    pantalla_imprimir("  MMU / Paginacion : ACTIVA (CR0.PG=1, 4 KB/pagina, 16 MB Identity)\n");
    pantalla_imprimir("  Registro CR3     : ");
    pantalla_imprimir_hex((uint32_t)directorio_paginas);
    pantalla_imprimir("  | Fin Kernel (_kernel_end): ");
    pantalla_imprimir_hex((uint32_t)&_kernel_end);
    pantalla_imprimir("\n");

    pantalla_imprimir("  Marcos totales   : ");
    pantalla_imprimir_int((int)TOTAL_MARCOS);
    pantalla_imprimir(" (16384 KB) | Usados: ");
    pantalla_imprimir_int((int)usados);
    pantalla_imprimir(" | Libres: ");
    pantalla_imprimir_int((int)libres);
    pantalla_imprimir("\n");

    pantalla_imprimir("  Desglose marcos  : Kernel/VGA=");
    pantalla_imprimir_int((int)marcos_reservados_kernel);
    pantalla_imprimir("  Dinamicos(alloc)=");
    pantalla_imprimir_int((int)marcos_asignados_dinamicos);
    pantalla_imprimir("  Libre=");
    pantalla_imprimir_int((int)(libres * 4U));
    pantalla_imprimir(" KB\n");
}

void memoria_traducir_virtual(uint32_t vaddr) {
    /* Descomposicion estandar x86 de 32 bits: 10 bits PD | 10 bits PT | 12 bits Offset */
    uint32_t pd_idx = (vaddr >> 22) & 0x3FFU;
    uint32_t pt_idx = (vaddr >> 12) & 0x3FFU;
    uint32_t offset = vaddr & 0xFFFU;

    pantalla_cambiar_color(COLOR_CYAN_CLARO, COLOR_NEGRO);
    pantalla_imprimir("Traduccion MMU Virtual -> Fisica para ");
    pantalla_imprimir_hex(vaddr);
    pantalla_imprimir(":\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);

    pantalla_imprimir("  PD_Index=");
    pantalla_imprimir_int((int)pd_idx);
    pantalla_imprimir("  PT_Index=");
    pantalla_imprimir_int((int)pt_idx);
    pantalla_imprimir("  Offset=");
    pantalla_imprimir_hex(offset);
    pantalla_imprimir("\n");

    uint32_t pde = directorio_paginas[pd_idx];
    if ((pde & 0x01U) == 0U) {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("  Resultado: Entrada PD No Presente -> causaria Page Fault (#PF, ISR 14).\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        return;
    }

    uint32_t* tabla = (uint32_t*)(pde & 0xFFFFF000U);
    uint32_t pte = tabla[pt_idx];
    if ((pte & 0x01U) == 0U) {
        pantalla_cambiar_color(COLOR_ROJO_CLARO, COLOR_NEGRO);
        pantalla_imprimir("  Resultado: Pagina No Presente en PT -> causaria Page Fault (#PF).\n");
        pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
        return;
    }

    uint32_t dir_fisica = (pte & 0xFFFFF000U) | offset;
    pantalla_cambiar_color(COLOR_VERDE_CLARO, COLOR_NEGRO);
    pantalla_imprimir("  PTE=");
    pantalla_imprimir_hex(pte);
    pantalla_imprimir(" (Present|RW) -> Direccion Fisica: ");
    pantalla_imprimir_hex(dir_fisica);
    pantalla_imprimir("\n");
    pantalla_cambiar_color(COLOR_BLANCO, COLOR_NEGRO);
}
