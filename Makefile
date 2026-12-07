# Makefile - Automatiza la compilación usando gcc-multilib y nasm en WSL

# Herramientas
CC = gcc
ASM = nasm
LD = ld

# Banderas (Opciones de compilación)
# -m32: Compilar a 32-bits
# -ffreestanding: Indica que estamos creando un SO (no hay bibliotecas estándar de C como <stdio.h>)
# -fno-pie, -fno-stack-protector: Evita opciones de seguridad de Linux que rompen el Kernel
CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -Werror -fno-exceptions -fno-pie -fno-stack-protector
ASMFLAGS = -f elf32
# -m elf_i386: Enlazar formato ELF 32-bits; -z noexecstack evita pila ejecutable
LDFLAGS = -m elf_i386 -z noexecstack -T boot/linker.ld -nostdlib

.PHONY: all run clean

# Cabeceras compartidas (recompilacion automatica al modificar cualquier .h)
HEADERS = $(wildcard arquitectura/*.h kernel/*.h subsistemas/*.h usuario/*.h)

# Archivos objeto a generar (23 objetos: 19 en C y 4 en ensamblador NASM)
OBJS = boot.o gdt_flush.o isr_asm.o klibc.o gdt.o idt_flush.o idt.o isr.o puertos.o pic.o memoria.o syscall.o timer.o teclado.o kernel.o pantalla.o planificador.o semaforo.o threads.o deadlocks.o vfs.o libsys.o shell.o

# Regla por defecto (la que se ejecuta al escribir "make")
all: miniOS.bin

# Regla para enlazar todos los objetos en el binario final
miniOS.bin: $(OBJS)
	$(LD) $(LDFLAGS) -o miniOS.bin $(OBJS)

# Reglas para ensamblador
boot.o: boot/boot.asm
	$(ASM) $(ASMFLAGS) boot/boot.asm -o boot.o

gdt_flush.o: arquitectura/gdt_flush.asm
	$(ASM) $(ASMFLAGS) arquitectura/gdt_flush.asm -o gdt_flush.o

idt_flush.o: arquitectura/idt_flush.asm
	$(ASM) $(ASMFLAGS) arquitectura/idt_flush.asm -o idt_flush.o

isr_asm.o: arquitectura/isr.asm
	$(ASM) $(ASMFLAGS) arquitectura/isr.asm -o isr_asm.o

# Reglas para C
klibc.o: kernel/klibc.c $(HEADERS)
	$(CC) $(CFLAGS) -c kernel/klibc.c -o klibc.o

kernel.o: kernel/kernel.c
	$(CC) $(CFLAGS) -c kernel/kernel.c -o kernel.o

pantalla.o: kernel/pantalla.c
	$(CC) $(CFLAGS) -c kernel/pantalla.c -o pantalla.o

gdt.o: arquitectura/gdt.c
	$(CC) $(CFLAGS) -c arquitectura/gdt.c -o gdt.o

idt.o: arquitectura/idt.c
	$(CC) $(CFLAGS) -c arquitectura/idt.c -o idt.o

isr.o: arquitectura/isr.c
	$(CC) $(CFLAGS) -c arquitectura/isr.c -o isr.o

timer.o: kernel/timer.c
	$(CC) $(CFLAGS) -c kernel/timer.c -o timer.o

puertos.o: arquitectura/puertos.c
	$(CC) $(CFLAGS) -c arquitectura/puertos.c -o puertos.o

pic.o: arquitectura/pic.c
	$(CC) $(CFLAGS) -c arquitectura/pic.c -o pic.o

memoria.o: arquitectura/memoria.c
	$(CC) $(CFLAGS) -c arquitectura/memoria.c -o memoria.o

syscall.o: arquitectura/syscall.c
	$(CC) $(CFLAGS) -c arquitectura/syscall.c -o syscall.o

teclado.o: kernel/teclado.c
	$(CC) $(CFLAGS) -c kernel/teclado.c -o teclado.o

planificador.o: subsistemas/planificador.c
	$(CC) $(CFLAGS) -c subsistemas/planificador.c -o planificador.o

semaforo.o: subsistemas/semaforo.c
	$(CC) $(CFLAGS) -c subsistemas/semaforo.c -o semaforo.o

threads.o: subsistemas/threads.c
	$(CC) $(CFLAGS) -c subsistemas/threads.c -o threads.o

deadlocks.o: subsistemas/deadlocks.c
	$(CC) $(CFLAGS) -c subsistemas/deadlocks.c -o deadlocks.o

vfs.o: subsistemas/vfs.c
	$(CC) $(CFLAGS) -c subsistemas/vfs.c -o vfs.o

libsys.o: usuario/libsys.c
	$(CC) $(CFLAGS) -c usuario/libsys.c -o libsys.o

shell.o: usuario/shell.c
	$(CC) $(CFLAGS) -c usuario/shell.c -o shell.o

# Regla para ejecutar en QEMU
run: miniOS.bin
	qemu-system-i386 -kernel miniOS.bin

# Limpiar archivos generados
clean:
	rm -f *.o miniOS.bin