#include <minios/boot_custom/runtime.h>

void* memset(void* destination, int value, size_t count) {
    unsigned char* output = (unsigned char*)destination;
    while (count-- != 0) {
        *output++ = (unsigned char)value;
    }
    return destination;
}

void* memcpy(void* destination, const void* source, size_t count) {
    unsigned char* output = (unsigned char*)destination;
    const unsigned char* input = (const unsigned char*)source;
    while (count-- != 0) {
        *output++ = *input++;
    }
    return destination;
}
