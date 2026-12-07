#ifndef KLIBC_H
#define KLIBC_H

/*
 * klibc.h - Micro-biblioteca estandar del nucleo (entorno freestanding).
 * Al compilar con -ffreestanding y -nostdlib no disponemos de <stdint.h>,
 * <string.h> ni <stdlib.h>; centralizamos aqui tipos exactos y utilidades
 * de cadenas/conversion numerica para evitar duplicacion en los subsistemas.
 */

typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;
typedef int            int32_t;
typedef unsigned int   size_t;

/* Operaciones de cadenas y memoria */
int   kstrlen(const char* s);
int   kstrcmp(const char* a, const char* b);
int   kstrncmp(const char* a, const char* b, int n);
void  kstrcpy(char* dst, const char* src, int max_len);
void* kmemset(void* dst, uint8_t val, uint32_t n);

/* Conversion numerica decimal y hexadecimal */
void     kitoa(int valor, char* buffer);
void     kutoa_hex(uint32_t valor, char* buffer);
int      katoi(const char* s);
uint32_t katou_hex(const char* s);

#endif
