#include <cassert>
#include <minios/arch/x86_64/user_mode.hpp>
int main() {
    using namespace minios::arch::x86_64;
    static_assert(minios::user::kCallVector == 0x80);
    static_assert(minios::user::kAbiVersion == 1);
    static_assert(sizeof(minios::user::CallRequest) == 7 * sizeof(std::uint64_t));
    assert(valid_user_entry(0x400000, 0x804000));
    assert(!valid_user_entry(0, 0x804000));
    assert(!valid_user_entry(0x400000, 0));
    assert(!valid_user_entry(0x400000, 0x804008));
    assert(!valid_user_entry(1ULL << 47, 0x804000));
    assert(!valid_user_entry(0xffffffff80000000ULL, 0x804000));
    assert(!valid_user_entry(0x400000, 1ULL << 47));
    assert(!valid_user_address(UINT64_MAX));
    static_assert(kUserCodeSelector == 0x33 && kUserDataSelector == 0x2b);
}
