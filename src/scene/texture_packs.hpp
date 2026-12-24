#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace stageforge {

struct PackEntry {
    std::string name;
    bool on = true;
    std::size_t pictures = 0;
    bool operator==(const PackEntry&) const = default;
};

[[nodiscard]] std::filesystem::path packFolder(const std::filesystem::path& root,
                                               const std::string& name);
[[nodiscard]] std::vector<PackEntry> packsIn(const std::filesystem::path& root);
[[nodiscard]] std::string newPackName(const std::filesystem::path& root,
                                      const std::filesystem::path& from);
void addPack(const std::filesystem::path& root, const PackEntry& pack);
void turnPack(const std::filesystem::path& root, const std::string& name, bool on);
void raisePack(const std::filesystem::path& root, const std::string& name);

}  // namespace stageforge
