#ifndef PKEX_H
#define PKEX_H

#include <stdint.h>

/* Current version identifier */
#define PKEX_VER    0x02   // 00000000 00000010

#define PKEX_MAGIC  "PEXT"

#define PKX_VMIN(v)    ((v) & 0xff)
#define PKX_VMAJ(v)    (((v) >> 8) & 0xff)

/* zero value and NUL character */
#define PKX_NULL   0

#define PKXPORT(s) static const char[] __attribute__((used, section(".pkexport"), aligned(8))  __sym_##s = #s
#define PKIMPORT(m, s) static const char[] __attribute__((used, section(".pkimport")), aligned(8)) __imp_##s = m "," #s

struct pkex_header {
    char magic[4];
    uint16_t version;
    uint8_t name_offs;
    uint8_t padding;

    uint16_t stroffs;   /* String table offset */
    uint16_t doffs;     /* Dependencies table offset */
    uint16_t e_offs;    /* ELF file offset */
};

#endif
