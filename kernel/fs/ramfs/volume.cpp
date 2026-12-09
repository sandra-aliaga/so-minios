#include "volume.hpp"
namespace minios::fs::ramfs {
bool Volume::initialize(Storage storage) {
    if (ready_ || storage.allocate == nullptr || storage.release == nullptr) {
        return false;
    }
    storage_ = storage;
    ready_ = true;
    return true;
}
void Volume::unmount() {
    for (std::size_t i = 0; i < count_; ++i) {
        storage_.release(storage_.context, files_[i].data);
        files_[i] = {};
    }
    count_ = 0;
    ready_ = false;
    storage_ = {};
}
Volume::File* Volume::find(const char* name, std::size_t length) {
    for (std::size_t i = 0; i < count_; ++i) {
        std::size_t j = 0;
        while (j < length && files_[i].entry.name[j] == name[j]) {
            ++j;
        }
        if (j == length && files_[i].entry.name[j] == '\0') {
            return &files_[i];
        }
    }
    return nullptr;
}
Error Volume::create(const char* name, std::size_t length) {
    if (find(name, length) != nullptr) {
        return Error::AlreadyExists;
    }
    if (count_ == kMaxFiles) {
        return Error::NoSpace;
    }
    auto* data = static_cast<std::uint8_t*>(storage_.allocate(storage_.context));
    if (data == nullptr) {
        return Error::NoMemory;
    }
    for (std::size_t i = 0; i < kMaxFileBytes; ++i) {
        data[i] = 0;
    }
    auto& file = files_[count_];
    file = {};
    for (std::size_t i = 0; i < length; ++i) {
        file.entry.name[i] = name[i];
    }
    file.data = data;
    ++count_;
    return Error::None;
}
Transfer Volume::read(const char* name, std::size_t length, void* buffer, std::size_t capacity) {
    auto* file = find(name, length);
    if (file == nullptr) {
        return {Error::NotFound, 0};
    }
    const auto count = capacity < file->entry.byte_size ? capacity : file->entry.byte_size;
    auto* output = static_cast<std::uint8_t*>(buffer);
    for (std::size_t i = 0; i < count; ++i) {
        output[i] = file->data[i];
    }
    return {Error::None, static_cast<std::size_t>(count)};
}
Transfer Volume::write(const char* name, std::size_t length, const void* buffer,
                       std::size_t bytes) {
    auto* file = find(name, length);
    if (file == nullptr) {
        return {Error::NotFound, 0};
    }
    const auto* input = static_cast<const std::uint8_t*>(buffer);
    for (std::size_t i = 0; i < bytes; ++i) {
        file->data[i] = input[i];
    }
    for (std::size_t i = bytes; i < kMaxFileBytes; ++i) {
        file->data[i] = 0;
    }
    file->entry.byte_size = bytes;
    return {Error::None, bytes};
}
Transfer Volume::list(std::size_t index, DirectoryEntry& entry) const {
    if (index >= count_) {
        return {Error::None, 0};
    }
    entry = files_[index].entry;
    return {Error::None, 1};
}
} // namespace minios::fs::ramfs
