#include <minios/boot_custom/console.h>

#define kComPort 0x3f8

static void out8(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static uint8_t in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void console_init(void) {
    out8(kComPort + 1, 0x00); // sin interrupciones: el loader solo escribe
    out8(kComPort + 3, 0x80); // acceso al divisor
    out8(kComPort + 0, 0x01); // 115200 baudios
    out8(kComPort + 1, 0x00);
    out8(kComPort + 3, 0x03); // 8 bits, sin paridad, un bit de parada
    out8(kComPort + 2, 0xc7); // FIFO activo y limpio
    out8(kComPort + 4, 0x03);
}

static void console_put(char character) {
    while ((in8(kComPort + 5) & 0x20) == 0) {
    }
    out8(kComPort, (uint8_t)character);
}

void console_print(const char* text) {
    while (*text != '\0') {
        if (*text == '\n') {
            console_put('\r');
        }
        console_put(*text++);
    }
}

void console_print_section(const char* title) {
    if (title == 0) {
        return;
    }
    console_print("\n\x1b[1;36m");
    console_print(title);
    console_print("\x1b[0m\n");
}

void console_print_hex(uint64_t value) {
    char digits[17];
    digits[16] = '\0';
    for (int index = 15; index >= 0; --index) {
        digits[index] = "0123456789abcdef"[value & 0xf];
        value >>= 4;
    }
    console_print("0x");
    console_print(digits);
}

void console_print_dec(uint64_t value) {
    char digits[21];
    int index = 20;
    digits[20] = '\0';
    do {
        digits[--index] = (char)('0' + (value % 10));
        value /= 10;
    } while (value != 0 && index > 0);
    console_print(&digits[index]);
}

void console_fail(const char* reason) {
    console_print("MINIOS_LOADER_FAIL ");
    console_print(reason);
    console_print("\n");
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}
