#include <cstddef>
extern "C" void* memset(void* destination, int value, std::size_t bytes) {
    auto* output = static_cast<unsigned char*>(destination);
    for (std::size_t i = 0; i < bytes; ++i) {
        output[i] = static_cast<unsigned char>(value);
    }
    return destination;
}
extern "C" void* memcpy(void* destination, const void* source, std::size_t bytes) {
    auto* output = static_cast<unsigned char*>(destination);
    const auto* input = static_cast<const unsigned char*>(source);
    for (std::size_t i = 0; i < bytes; ++i) {
        output[i] = input[i];
    }
    return destination;
}
