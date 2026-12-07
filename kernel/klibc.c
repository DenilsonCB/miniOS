#include "klibc.h"

int kstrlen(const char* s) {
    int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

int kstrcmp(const char* a, const char* b) {
    while (*a != '\0' && (*a == *b)) {
        a++;
        b++;
    }
    return *(const unsigned char*)a - *(const unsigned char*)b;
}

int kstrncmp(const char* a, const char* b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            return (unsigned char)a[i] - (unsigned char)b[i];
        }
        if (a[i] == '\0') {
            return 0;
        }
    }
    return 0;
}

void kstrcpy(char* dst, const char* src, int max_len) {
    if (max_len <= 0) {
        return;
    }
    int i = 0;
    while (src[i] != '\0' && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

void* kmemset(void* dst, uint8_t val, uint32_t n) {
    uint8_t* ptr = (uint8_t*)dst;
    for (uint32_t i = 0; i < n; i++) {
        ptr[i] = val;
    }
    return dst;
}

/* Convierte un entero con signo de 32 bits a cadena decimal terminada en '\0' */
void kitoa(int valor, char* buffer) {
    int pos = 0;
    uint32_t mag;

    if (valor == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    if (valor < 0) {
        buffer[pos++] = '-';
        mag = (uint32_t)(-(valor + 1)) + 1U;
    } else {
        mag = (uint32_t)valor;
    }

    char temp[12];
    int tpos = 0;
    while (mag > 0) {
        temp[tpos++] = (char)((mag % 10U) + '0');
        mag /= 10U;
    }

    for (int i = tpos - 1; i >= 0; i--) {
        buffer[pos++] = temp[i];
    }
    buffer[pos] = '\0';
}

/* Convierte un entero sin signo de 32 bits a formato hexadecimal "0x00000000" */
void kutoa_hex(uint32_t valor, char* buffer) {
    static const char digitos[] = "0123456789ABCDEF";
    buffer[0] = '0';
    buffer[1] = 'x';
    for (int i = 0; i < 8; i++) {
        uint32_t nibble = (valor >> (28 - i * 4)) & 0x0FU;
        buffer[2 + i] = digitos[nibble];
    }
    buffer[10] = '\0';
}

int katoi(const char* s) {
    int resultado = 0;
    int signo = 1;
    int i = 0;

    while (s[i] == ' ' || s[i] == '\t') {
        i++;
    }
    if (s[i] == '-') {
        signo = -1;
        i++;
    } else if (s[i] == '+') {
        i++;
    }

    while (s[i] >= '0' && s[i] <= '9') {
        resultado = resultado * 10 + (s[i] - '0');
        i++;
    }
    return resultado * signo;
}

uint32_t katou_hex(const char* s) {
    uint32_t resultado = 0;
    int i = 0;

    while (s[i] == ' ' || s[i] == '\t') {
        i++;
    }
    if (s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
        i += 2;
    }

    while (s[i] != '\0') {
        char c = s[i];
        uint32_t dig;
        if (c >= '0' && c <= '9') {
            dig = (uint32_t)(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            dig = (uint32_t)(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            dig = (uint32_t)(c - 'A' + 10);
        } else {
            break;
        }
        resultado = (resultado << 4) | dig;
        i++;
    }
    return resultado;
}
