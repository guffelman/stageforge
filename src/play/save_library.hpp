#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

#include "stagekit/plugin/game.hpp"

namespace stageforge {

struct SaveFile {
    std::filesystem::path file;
    std::vector<stagekit::SavedGame> games;
};

struct SaveFolder {
    std::string title;
    std::filesystem::path path;
    bool added = false;
    std::vector<SaveFile> files;
};

class SaveLibrary {
public:
    SaveLibrary(std::filesystem::path settings, std::filesystem::path bundled);

    [[nodiscard]] const std::vector<SaveFolder>& folders() const { return folders_; }
    [[nodiscard]] std::optional<stagekit::SaveChoice> chosen() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

    void use(const stagekit::IGame& game, const std::filesystem::path& program);
    void scan();
    void choose(const std::optional<stagekit::SaveChoice>& choice);
    void chooseFile(const std::filesystem::path& file);
    void addFolder(const std::filesystem::path& folder);
    void removeFolder(const std::filesystem::path& folder);

private:
    struct Kept {
        std::optional<stagekit::SaveChoice> choice;
        std::vector<std::filesystem::path> folders;
    };

    [[nodiscard]] std::vector<SaveFolder> find(const std::string& title,
                                               const std::filesystem::path& root) const;
    void addFound(const std::string& title, const std::filesystem::path& root);
    void read();
    void write(const std::function<void(nlohmann::json& kept)>& change);

    std::filesystem::path settings_;
    std::filesystem::path bundled_;
    const stagekit::IGame* game_ = nullptr;
    std::filesystem::path program_;
    std::map<std::string, Kept> kept_;
    std::vector<SaveFolder> folders_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
