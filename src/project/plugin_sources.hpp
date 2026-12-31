#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>

namespace stageforge {

struct FolderStamp {
    std::uint64_t files = 0;
    std::uint64_t bytes = 0;
    std::int64_t newest = 0;
    bool operator==(const FolderStamp&) const = default;
};

using FileHashes = std::map<std::string, std::uint64_t>;

class PluginSources {
public:
    PluginSources() = default;
    explicit PluginSources(std::filesystem::path file);

    void note(const std::filesystem::path& copy, const std::filesystem::path& source,
              const std::filesystem::path& bundled);
    void noteGit(const std::filesystem::path& copy, const std::string& address);
    void noteCopies(const std::filesystem::path& copy, const FileHashes& files);

    [[nodiscard]] std::optional<std::filesystem::path> newer(const std::filesystem::path& copy,
                                                             const std::filesystem::path& bundled);
    [[nodiscard]] std::string gitAddress(const std::filesystem::path& copy) const;
    [[nodiscard]] FileHashes copies(const std::filesystem::path& copy) const;

private:
    struct Source {
        std::filesystem::path folder;
        FolderStamp stamp;
        FileHashes files;
        bool isBundled = false;
        std::string address;
        FileHashes copies;
    };

    [[nodiscard]] static std::filesystem::path folderOf(const Source& source,
                                                        const std::filesystem::path& bundled);
    void read();
    void change(const std::filesystem::path& copy, const std::function<void(Source&)>& edit);
    void save() const;

    std::filesystem::path file_;
    std::map<std::filesystem::path, Source> sources_;
};

}  // namespace stageforge
