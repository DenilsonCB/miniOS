#include "libsys.h"
#include "../arquitectura/syscall.h"

/* Dispara la interrupcion de software int 0x80 pasando EAX=num, EBX=arg1, ECX=arg2 */
uint32_t syscall_invocar(uint32_t num, uint32_t arg1, uint32_t arg2) {
    uint32_t ret;
    __asm__ __volatile__(
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(arg1), "c"(arg2)
        : "memory"
    );
    return ret;
}

uint32_t sys_write(const char* texto) {
    return syscall_invocar(SYS_WRITE, (uint32_t)texto, 0);
}

char sys_getchar(void) {
    return (char)syscall_invocar(SYS_GETCHAR, 0, 0);
}

uint32_t sys_uptime_ticks(void) {
    return syscall_invocar(SYS_UPTIME, 0, 0);
}

uint32_t sys_ps(void) {
    return syscall_invocar(SYS_PS, 0, 0);
}

uint32_t sys_meminfo(void) {
    return syscall_invocar(SYS_MEMINFO, 0, 0);
}

uint32_t sys_yield(void) {
    return syscall_invocar(SYS_YIELD, 0, 0);
}
