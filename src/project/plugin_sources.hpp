#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>

namespace stageforge {

struct FolderStamp {
    std::uint64_t files = 0;
    std::uint64_t bytes = 0;
    std::int64_t newest = 0;
    bool operator==(const FolderStamp&) const = default;
};

class PluginSources {
public:
    PluginSources() = default;
    explicit PluginSources(std::filesystem::path file);

    void note(const std::filesystem::path& copy, const std::filesystem::path& source);
    void forget(const std::filesystem::path& copy);

    [[nodiscard]] std::optional<std::filesystem::path> newer(
        const std::filesystem::path& copy) const;

private:
    struct Source {
        std::filesystem::path folder;
        FolderStamp stamp;
    };

    void save() const;

    std::filesystem::path file_;
    std::map<std::filesystem::path, Source> sources_;
};

}  // namespace stageforge
