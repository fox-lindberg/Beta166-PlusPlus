// File: PropertyManager.cpp
// Role: Plain key=value server.properties persistence matching Beta 1.6.6 server.
#include "b166/server/PropertyManager.hpp"

#include <fstream>

namespace b166::server {

PropertyManager::PropertyManager(const std::filesystem::path& path) : path_(path) {
    std::ifstream ifs(path_);
    if (!ifs) {
        dirty_ = true;
        return;
    }

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        if (!val.empty() && val.back() == '\r') val.pop_back();
        props_[std::move(key)] = std::move(val);
    }
}

std::string PropertyManager::getString(const std::string& key, const std::string& defaultVal) {
    auto it = props_.find(key);
    if (it != props_.end()) return it->second;
    props_[key] = defaultVal;
    dirty_ = true;
    return defaultVal;
}

i32 PropertyManager::getInt(const std::string& key, i32 defaultVal) {
    std::string s = getString(key, std::to_string(defaultVal));
    try {
        return std::stoi(s);
    } catch (...) {
        props_[key] = std::to_string(defaultVal);
        dirty_ = true;
        return defaultVal;
    }
}

bool PropertyManager::getBool(const std::string& key, bool defaultVal) {
    std::string s = getString(key, defaultVal ? "true" : "false");
    return s == "true" || s == "1";
}

void PropertyManager::save() {
    if (!dirty_) return;
    std::ofstream ofs(path_, std::ios::trunc);
    if (!ofs) return;
    ofs << "#Minecraft Beta 1.6.6 server properties\n";
    for (const auto& [k, v] : props_) {
        ofs << k << "=" << v << "\n";
    }
    dirty_ = false;
}

} // namespace b166::server
