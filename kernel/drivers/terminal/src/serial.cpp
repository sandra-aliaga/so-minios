#include <minios/arch/x86_64/io.hpp>
#include <minios/drivers/serial.hpp>

namespace minios::drivers::serial {
namespace {

constexpr std::uint16_t kCom1 = 0x3f8;
constexpr unsigned kPollBudget = 100000;
bool initialized = false;

bool write_character(char character) {
    if (!initialized) {
        return false;
    }
    for (unsigned attempt = 0; attempt < kPollBudget; ++attempt) {
        const auto status = arch::x86_64::read_port8(kCom1 + 5);
        if (status != 0xff && (status & 0x20) != 0) {
            arch::x86_64::write_port8(kCom1, static_cast<std::uint8_t>(character));
            return true;
        }
    }
    return false;
}

} // namespace

bool initialize() {
    initialized = false;
    using arch::x86_64::read_port8;
    using arch::x86_64::write_port8;
    write_port8(kCom1 + 1, 0x00);
    write_port8(kCom1 + 3, 0x80);
    write_port8(kCom1, 0x01); // Divisor: 115200 baudios.
    write_port8(kCom1 + 1, 0x00);
    write_port8(kCom1 + 3, 0x03); // 8 bits, sin paridad, un bit de parada.
    write_port8(kCom1 + 2, 0xc7);
    write_port8(kCom1 + 4, 0x1e);
    write_port8(kCom1, 0xae);
    bool loopback_ok = false;
    for (unsigned attempt = 0; attempt < kPollBudget; ++attempt) {
        const auto status = read_port8(kCom1 + 5);
        if (status != 0xff && (status & 0x01) != 0) {
            loopback_ok = read_port8(kCom1) == 0xae;
            break;
        }
    }
    write_port8(kCom1 + 4, 0x0f);
    initialized = loopback_ok;
    return initialized;
}

Transfer read_bytes(std::uint8_t* buffer, std::size_t capacity) {
    if (capacity == 0) {
        return {0, false};
    }
    if (!initialized || buffer == nullptr) {
        return {0, true};
    }
    std::size_t count = 0;
    while (count < capacity) {
        const auto status = arch::x86_64::read_port8(kCom1 + 5);
        if (status == 0xff || (status & 0x1e) != 0) {
            if (status != 0xff && (status & 1) != 0) {
                (void)arch::x86_64::read_port8(kCom1);
            }
            return {count, true};
        }
        if ((status & 1) == 0) {
            break;
        }
        buffer[count++] = arch::x86_64::read_port8(kCom1);
    }
    return {count, false};
}
Transfer write_bytes(const std::uint8_t* buffer, std::size_t bytes) {
    if (bytes == 0) {
        return {0, false};
    }
    if (!initialized || buffer == nullptr) {
        return {0, true};
    }
    std::size_t count = 0;
    while (count < bytes) {
        const auto status = arch::x86_64::read_port8(kCom1 + 5);
        if (status == 0xff) {
            return {count, true};
        }
        if ((status & 0x20) == 0) {
            break;
        }
        arch::x86_64::write_port8(kCom1, buffer[count++]);
    }
    return {count, false};
}
bool try_write(const char* message) {
    if (message == nullptr || !initialized) {
        return false;
    }
    for (; *message != '\0'; ++message) {
        if (*message == '\n' && !write_character('\r')) {
            return false;
        }
        if (!write_character(*message)) {
            return false;
        }
    }
    return true;
}

void write(const char* message) { (void)try_write(message); }

void write_hex(std::uint64_t value) {
    constexpr char kDigits[] = "0123456789abcdef";
    char buffer[19];
    buffer[0] = '0';
    buffer[1] = 'x';
    for (unsigned index = 0; index < 16; ++index) {
        buffer[index + 2] = kDigits[(value >> ((15 - index) * 4)) & 0xf];
    }
    buffer[18] = '\0';
    write(buffer);
}

void write_decimal(std::uint64_t value) {
    char buffer[21];
    unsigned index = 20;
    buffer[index] = '\0';
    do {
        buffer[--index] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);
    write(buffer + index);
}

} // namespace minios::drivers::serial
