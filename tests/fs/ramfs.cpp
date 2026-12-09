#include <cassert>
#include <cstring>
#include <minios/fs/vfs.hpp>
using namespace minios;
namespace {
struct Pool {
    unsigned char data[fs::kMaxFiles][fs::kMaxFileBytes + 2]{};
    bool used[fs::kMaxFiles]{};
    std::size_t limit = fs::kMaxFiles;
    std::size_t live = 0;
};
void* allocate(void* context) {
    auto& pool = *static_cast<Pool*>(context);
    for (std::size_t i = 0; i < pool.limit; ++i) {
        if (!pool.used[i]) {
            pool.used[i] = true;
            ++pool.live;
            std::memset(pool.data[i], 0xa5, sizeof(pool.data[i]));
            return pool.data[i] + 1;
        }
    }
    return nullptr;
}
void release(void* context, void* pointer) {
    auto& pool = *static_cast<Pool*>(context);
    for (std::size_t i = 0; i < fs::kMaxFiles; ++i) {
        if (pointer == pool.data[i] + 1) {
            assert(pool.used[i] && pool.data[i][0] == 0xa5 &&
                   pool.data[i][fs::kMaxFileBytes + 1] == 0xa5);
            pool.used[i] = false;
            --pool.live;
            return;
        }
    }
    assert(false);
}
} // namespace
int main() {
    using fs::Error;
    Pool pool;
    fs::DirectoryEntry entry{};
    assert(fs::create("/a", 2) == Error::NotReady);
    assert(fs::list(0, entry).error == Error::NotReady);
    fs::unmount();
    assert(!fs::initialize({&pool, nullptr, release}));
    assert(!fs::initialize({&pool, allocate, nullptr}));
    assert(fs::initialize({&pool, allocate, release}));
    assert(!fs::initialize({&pool, allocate, release}));
    const char* invalid[]{"", "/", "a", "/.", "/..", "/a/b", "//a", "/a b", "/a/"};
    for (auto path : invalid) {
        assert(fs::create(path, std::strlen(path)) == Error::InvalidPath);
    }
    assert(fs::create(nullptr, 2) == Error::InvalidPath);
    const char nul[]{'/', 'a', '\0', 'b'};
    assert(fs::create(nul, sizeof(nul)) == Error::InvalidPath);
    assert(fs::create("/a", SIZE_MAX) == Error::InvalidPath);
    assert(pool.live == 0);
    pool.limit = 0;
    assert(fs::create("/a", 2) == Error::NoMemory);
    assert(fs::list(0, entry).bytes == 0 && entry.name[0] == '\0');
    pool.limit = fs::kMaxFiles;
    assert(fs::create("/a", 2) == Error::None && pool.live == 1);
    assert(fs::create("/a", 2) == Error::AlreadyExists && pool.live == 1);
    char buffer[fs::kMaxFileBytes + 1]{};
    assert(fs::read("/a", 2, buffer, sizeof(buffer)).bytes == 0);
    assert(fs::read("/missing", 8, buffer, sizeof(buffer)).error == Error::NotFound);
    const char binary[]{'x', '\0', 'z'};
    assert(fs::write("/a", 2, binary, sizeof(binary)).bytes == sizeof(binary));
    assert(fs::read("/a", 2, buffer, 2).bytes == 2 && std::memcmp(buffer, binary, 2) == 0);
    assert(fs::write("/a", 2, nullptr, 1).error == Error::InvalidArgument);
    assert(fs::write("/a", 2, buffer, sizeof(buffer)).error == Error::TooBig);
    assert(fs::read("/a", 2, buffer, sizeof(buffer)).bytes == 3 && buffer[2] == 'z');
    assert(fs::read("/a", 2, nullptr, 1).error == Error::InvalidArgument);
    assert(fs::read("/a", 2, nullptr, 0).bytes == 0);
    std::memset(buffer, 'q', fs::kMaxFileBytes);
    assert(fs::write("/a", 2, buffer, fs::kMaxFileBytes).bytes == fs::kMaxFileBytes);
    assert(fs::write("/a", 2, "h", 1).bytes == 1);
    std::memset(buffer, '!', sizeof(buffer));
    assert(fs::read("/a", 2, buffer, sizeof(buffer)).bytes == 1 && buffer[0] == 'h' &&
           buffer[1] == '!');
    assert(fs::list(0, entry).bytes == 1 && std::strcmp(entry.name, "a") == 0 &&
           entry.byte_size == 1);
    assert(fs::write("/a", 2, nullptr, 0).bytes == 0);
    for (std::size_t i = 1; i < fs::kMaxFiles; ++i) {
        char path[]{'/', 'n', static_cast<char>('0' + i)};
        assert(fs::create(path, sizeof(path)) == Error::None);
        assert(fs::list(i, entry).bytes == 1 && entry.name[1] == path[2]);
    }
    assert(fs::create("/full", 5) == Error::NoSpace);
    assert(pool.live == fs::kMaxFiles);
    assert(fs::list(fs::kMaxFiles, entry).bytes == 0 && entry.name[0] == '\0');
    assert(fs::list(SIZE_MAX, entry).error == Error::InvalidArgument);
    fs::unmount();
    assert(pool.live == 0 && fs::read("/a", 2, buffer, sizeof(buffer)).error == Error::NotReady);
    assert(fs::initialize({&pool, allocate, release}));
    assert(fs::list(0, entry).bytes == 0);
    char path[fs::kMaxPathLength + 1];
    std::memset(path, 'a', sizeof(path));
    path[0] = '/';
    assert(fs::create(path, fs::kMaxPathLength) == Error::None);
    assert(fs::create(path, sizeof(path)) == Error::InvalidPath);
    fs::unmount();
    assert(pool.live == 0);
}
