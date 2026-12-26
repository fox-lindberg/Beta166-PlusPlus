// File: JarReader.hpp
// Role: Zero-dependency ZIP/JAR archive reader backed by system zlib for loading
//       Beta 1.6.6 assets directly from original_jar/client-b1.6.6.jar at runtime.
#pragma once

#include "b166/util/Types.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace b166::client {

class JarReader {
public:
    explicit JarReader(const std::filesystem::path& jarPath);

    bool isOpen() const noexcept { return isOpen_; }
    bool hasEntry(const std::string& name) const noexcept;
    std::optional<std::vector<u8>> readEntry(const std::string& name) const;
    std::vector<std::string> listEntries() const;

private:
    struct Entry {
        u16 method = 0; // 0 = stored, 8 = deflate
        u32 compressedSize = 0;
        u32 uncompressedSize = 0;
        u32 localHeaderOffset = 0;
    };

    std::filesystem::path path_;
    std::unordered_map<std::string, Entry> entries_;
    bool isOpen_ = false;
};

} // namespace b166::client
