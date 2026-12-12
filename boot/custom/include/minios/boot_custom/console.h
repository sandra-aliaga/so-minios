#pragma once

// Diagnóstico por COM1. Se usa el puerto serie directamente y no ConOut porque
// la consola del firmware deja de existir después de ExitBootServices, justo en
// el tramo donde más importa poder explicar un fallo.

#include <stdint.h>

void console_init(void);
void console_print(const char* text);
// Emite un encabezado de sección con estilo ANSI clásico centralizado en console.c.
void console_print_section(const char* title);
void console_print_hex(uint64_t value);
void console_print_dec(uint64_t value);

// Informa el motivo y detiene la CPU: no se entrega un contrato a medias.
__attribute__((noreturn)) void console_fail(const char* reason);
