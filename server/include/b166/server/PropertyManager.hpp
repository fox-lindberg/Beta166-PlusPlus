// File: PropertyManager.hpp
// Role: Beta 1.6.6 server.properties loader/saver matching vanilla keys and defaults.
#pragma once

#include "b166/util/Types.hpp"

#include <filesystem>
#include <string>
#include <unordered_map>

namespace b166::server {

class PropertyManager {
public:
    explicit PropertyManager(const std::filesystem::path& path);

    std::string getString(const std::string& key, const std::string& defaultVal);
    i32 getInt(const std::string& key, i32 defaultVal);
    bool getBool(const std::string& key, bool defaultVal);

    void save();

private:
    std::filesystem::path path_;
    std::unordered_map<std::string, std::string> props_;
    bool dirty_ = false;
};

} // namespace b166::server
