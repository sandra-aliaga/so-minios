#pragma once

// El loader se compila freestanding y sin librería estándar, pero el compilador
// genera llamadas a estas dos funciones para copias y rellenos. Se definen aquí
// para que ambas mitades las compartan.

#include <stddef.h>

void* memset(void* destination, int value, size_t count);
void* memcpy(void* destination, const void* source, size_t count);
