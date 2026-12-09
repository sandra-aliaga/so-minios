#pragma once
#include <minios/fs/vfs.hpp>
namespace minios::fs::ramfs {
class Volume {
  public:
    Volume() = default;
    Volume(const Volume&) = delete;
    Volume& operator=(const Volume&) = delete;
    bool initialize(Storage storage);
    void unmount();
    Error create(const char* name, std::size_t length);
    Transfer read(const char* name, std::size_t length, void* buffer, std::size_t capacity);
    Transfer write(const char* name, std::size_t length, const void* buffer, std::size_t bytes);
    Transfer list(std::size_t index, DirectoryEntry& entry) const;
    bool ready() const { return ready_; }

  private:
    struct File {
        DirectoryEntry entry;
        std::uint8_t* data;
    };
    File* find(const char* name, std::size_t length);
    File files_[kMaxFiles]{};
    Storage storage_{};
    std::size_t count_ = 0;
    bool ready_ = false;
};
} // namespace minios::fs::ramfs
