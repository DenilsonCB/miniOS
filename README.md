# miniOS — Sistema Operativo x86 de 32 bits

Proyecto Final de **Sistemas Operativos** (VI Ciclo · 2026-B)  
Universidad Nacional de San Agustín de Arequipa (UNSA) — EPIS  
**Docente:** MSc. Norman Patrick Harvey Arce

**Integrantes (Grupo 7):**
- Carrillo Villalta, Gustavo Alonso
- Choquehuanca Bedoya, Brayan Denilson
- Condori Caira, Antony Beltran
- Sencia Ale, Bryan Daniel
- Sivincha Machaca, Saul Andre

---

## Descripción

`miniOS` es un sistema operativo básico de 32 bits para arquitectura x86 escrito en C (*freestanding*) y Assembly (NASM), preparado para ejecutarse en el emulador QEMU. Implementa arranque Multiboot, tablas GDT/IDT, manejo de interrupciones con PIC 8259 y reloj PIT (100 Hz), llamadas al sistema vía `int 0x80`, paginación de 16 MB con gestor de marcos físicos, entrada/salida VGA y teclado PS/2, planificación de procesos e hilos con semáforos, detección/evitación de deadlocks, un sistema de archivos en memoria (VFS) y una shell interactiva.

## Estructura del Repositorio

```text
miniOS/
├── boot/            # Arranque Multiboot (boot.asm) y script de enlace (linker.ld)
├── arquitectura/    # GDT, IDT, ISR, PIC, puertos E/S, memoria/paginación y syscalls
├── kernel/          # Punto de entrada (kernel.c), klibc, pantalla VGA, teclado y timer
├── subsistemas/     # PCB, planificador, semáforos, threads, deadlocks y VFS
├── usuario/         # Wrappers de llamadas al sistema (libsys) y shell interactiva
└── Makefile         # Reglas de compilación y ejecución en QEMU
```

## Compilación y Ejecución

En Ubuntu / Debian o WSL2:

```bash
sudo apt update && sudo apt install -y build-essential gcc-multilib nasm qemu-system-x86
make clean
make
make run
```

## Comandos de la Shell

- **Sistema:** `help`, `clear`, `info`, `uptime`, `syscall`
- **Memoria:** `mem`, `alloc <n>`, `free <marco>`, `v2p <hex>`
- **Procesos y CPU:** `ps`, `run [nom] [raf] [prio]`, `kill <pid>`, `rr [q]`, `sched`
- **Hilos y sincronización:** `threads`, `race [nomutex|mutex]`, `prodcons`
- **Deadlocks:** `deadlock [2|3]`, `banker`
- **Archivos (VFS):** `ls`, `touch <f>`, `write <f> <txt>`, `cat <f>`, `rm <f>`, `df`
