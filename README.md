# miniOS v2.0 — Mini Sistema Operativo Educativo (x86 32-bits)

Proyecto Final del curso de **Sistemas Operativos** (VI Ciclo · Semestre 2026-B)  
**Universidad Nacional de San Agustín de Arequipa (UNSA)** — Escuela Profesional de Ingeniería de Sistemas (EPIS)  
**Docente:** MSc. Norman Patrick Harvey Arce

### Integrantes (Grupo 7)
- Carrillo Villalta, Gustavo Alonso
- Choquehuanca Bedoya, Brayan Denilson
- Condori Caira, Antony Beltran
- Sencia Ale, Bryan Daniel
- Sivincha Machaca, Saul Andre

---

## Descripción General

`miniOS` es un sistema operativo educativo de 32 bits para arquitectura x86 desarrollado en **C estándar (*freestanding*)** y **Assembly (NASM)**, enlazado a partir de **23 módulos objeto** (19 en C y 4 en NASM) para ejecutarse sobre el emulador **QEMU**. Opera como núcleo monolítico educativo en Anillo 0 con interfaz de llamadas al sistema vía `int 0x80` en la IDT, reloj hardware PIT a 100 Hz y trazas deterministas desde la Shell, compilando sin advertencias bajo `-Wall -Wextra -Werror` y `-z noexecstack`.

## Cumplimiento de los 9 Subsistemas Obligatorios

| # | Subsistema | Implementación en el repositorio | Comandos de prueba |
|---|---|---|---|
| 1 | **Kernel y Arranque (Boot)** | `boot/boot.asm`, `boot/linker.ld`, `kernel/kernel.c`, `kernel/klibc.*`, `kernel/timer.*`, `arquitectura/gdt.*`, `idt.*`, `isr.*`, `pic.*` | Arranque, `info`, `uptime` |
| 2 | **Shell y Llamadas al Sistema** | `usuario/shell.*`, `usuario/libsys.*`, `arquitectura/syscall.*` (`int 0x80`) | `help`, `clear`, `syscall` |
| 3 | **Gestión de Procesos y PCB** | `subsistemas/pcb.h`, `subsistemas/planificador.*` | `ps`, `run`, `kill` |
| 4 | **Planificación de CPU** | `subsistemas/planificador.*` (Round Robin, FCFS, Prioridades) | `rr [q]`, `sched` |
| 5 | **Threads y Sincronización** | `subsistemas/threads.*`, `subsistemas/semaforo.*` (TCB, Mutex, semáforos contadores FIFO) | `threads`, `race`, `prodcons` |
| 6 | **Memoria y Paginación** | `arquitectura/memoria.*` (Paginación 16 MB `CR3`/`CR0`, Bitmap PMM 4096 marcos, `kmalloc`, `v2p`) | `mem`, `alloc`, `free`, `v2p` |
| 7 | **Manejo de E/S** | `kernel/pantalla.*` (VGA `0xB8000` + cursor CRT), `kernel/teclado.*` (PS/2 buffer circular + `Shift` + `HLT`), `arquitectura/puertos.*` | Eco interactivo, `Shift`, scroll |
| 8 | **Sistema de Archivos Virtual (VFS)** | `subsistemas/vfs.*` (RAMDisk de 16 inodos con permisos y timestamp en ticks) | `ls`, `touch`, `write`, `cat`, `rm`, `df` |
| 9 | **Detección y Evitación de Deadlocks** | `subsistemas/deadlocks.*` (DFS 3 colores en grafo RAG + Algoritmo del Banquero) | `deadlock [2\|3]`, `banker` |

## Estructura del Repositorio

```text
miniOS/
├── .github/workflows/ci.yml   # Compilacion estricta y smoke test QEMU
├── boot/                      # Cabecera Multiboot (boot.asm) y script linker.ld
├── arquitectura/              # GDT, IDT, ISR, PIC 8259, puertos E/S, memoria/PMM, syscall int 0x80
├── kernel/                    # kernel_main, klibc, VGA (pantalla), PS/2 (teclado) y PIT (timer)
├── subsistemas/               # PCB, planificador, semaforos, threads, deadlocks y VFS
├── usuario/                   # Envoltorios de syscalls (libsys) e interprete (shell)
└── Makefile                   # Compilacion GCC -m32 freestanding, NASM, LD y ejecucion QEMU
```

## Requisitos, Compilación y Ejecución

En **Ubuntu / Debian** o **WSL2 (Windows 10/11 con WSLg)**:

```bash
sudo apt update && sudo apt install -y build-essential gcc-multilib nasm qemu-system-x86
make clean
make
make run
```

## Catálogo de Comandos de la Shell (25 Comandos)

- **Sistema y Syscalls:** `help`, `clear`, `info`, `uptime`, `syscall`
- **Memoria y Paginación:** `mem`, `alloc <n>`, `free <marco>`, `v2p <hex>`
- **Procesos y Planificación:** `ps`, `run [nom] [raf] [prio]`, `kill <pid>`, `rr [q]`, `sched`
- **Threads y Sincronización:** `threads`, `race [nomutex|mutex]`, `prodcons`
- **Interbloqueos (Deadlocks):** `deadlock [2|3]`, `banker`
- **Sistema de Archivos (VFS):** `ls`, `touch <f>`, `write <f> <txt>`, `cat <f>`, `rm <f>`, `df`
