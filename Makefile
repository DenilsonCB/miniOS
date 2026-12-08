# Makefile para compilar y ejecutar miniOS en QEMU

CC = gcc
ASM = nasm
LD = ld

# Banderas para compilar un kernel de 32 bits sin libreria estandar de C
CFLAGS = -m32 -ffreestanding -O2 -Wall -Wextra -Werror -fno-pie -fno-stack-protector
ASMFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T boot/linker.ld -nostdlib

OBJS = boot.o gdt_flush.o idt_flush.o isr_asm.o \
       klibc.o kernel.o pantalla.o teclado.o timer.o \
       gdt.o idt.o isr.o puertos.o pic.o memoria.o syscall.o \
       planificador.o semaforo.o threads.o deadlocks.o vfs.o \
       libsys.o shell.o

.PHONY: all run clean

all: miniOS.bin

miniOS.bin: $(OBJS)
	$(LD) $(LDFLAGS) -o miniOS.bin $(OBJS)

# Archivos en ensamblador (NASM)
boot.o: boot/boot.asm
	$(ASM) $(ASMFLAGS) $< -o $@

gdt_flush.o: arquitectura/gdt_flush.asm
	$(ASM) $(ASMFLAGS) $< -o $@

idt_flush.o: arquitectura/idt_flush.asm
	$(ASM) $(ASMFLAGS) $< -o $@

isr_asm.o: arquitectura/isr.asm
	$(ASM) $(ASMFLAGS) $< -o $@

# Reglas por carpeta para archivos en C
%.o: kernel/%.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: arquitectura/%.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: subsistemas/%.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: usuario/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: miniOS.bin
	qemu-system-i386 -kernel miniOS.bin

clean:
	rm -f *.o miniOS.bin
