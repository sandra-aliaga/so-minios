#include "../ramfs/volume.hpp"
#include <minios/fs/vfs.hpp>
namespace minios::fs {
namespace {
ramfs::Volume volume;
bool valid_path(const char* path, std::size_t length) {
    if (path == nullptr || length < 2 || length > kMaxPathLength || path[0] != '/') {
        return false;
    }
    if ((length == 2 && path[1] == '.') || (length == 3 && path[1] == '.' && path[2] == '.')) {
        return false;
    }
    for (std::size_t i = 1; i < length; ++i) {
        const char c = path[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '.' || c == '_' || c == '-')) {
            return false;
        }
    }
    return true;
}
Error check_path(const char* path, std::size_t length) {
    if (!volume.ready()) {
        return Error::NotReady;
    }
    return valid_path(path, length) ? Error::None : Error::InvalidPath;
}
} // namespace
bool initialize(Storage storage) { return volume.initialize(storage); }
void unmount() { volume.unmount(); }
Error create(const char* path, std::size_t length) {
    const auto error = check_path(path, length);
    return error == Error::None ? volume.create(path + 1, length - 1) : error;
}
Transfer read(const char* path, std::size_t length, void* buffer, std::size_t capacity) {
    const auto error = check_path(path, length);
    if (error != Error::None) {
        return {error, 0};
    }
    if (capacity != 0 && buffer == nullptr) {
        return {Error::InvalidArgument, 0};
    }
    return volume.read(path + 1, length - 1, buffer, capacity);
}
Transfer write(const char* path, std::size_t length, const void* buffer, std::size_t bytes) {
    const auto error = check_path(path, length);
    if (error != Error::None) {
        return {error, 0};
    }
    if (bytes > kMaxFileBytes) {
        return {Error::TooBig, 0};
    }
    if (bytes != 0 && buffer == nullptr) {
        return {Error::InvalidArgument, 0};
    }
    return volume.write(path + 1, length - 1, buffer, bytes);
}
Transfer list(std::size_t index, DirectoryEntry& entry) {
    entry = {};
    if (!volume.ready()) {
        return {Error::NotReady, 0};
    }
    if (index > kMaxFiles) {
        return {Error::InvalidArgument, 0};
    }
    return volume.list(index, entry);
}
} // namespace minios::fs
