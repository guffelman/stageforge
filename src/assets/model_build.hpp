#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "courage/game/game_data.hpp"
#include "scene/model_edit.hpp"

namespace stageforge {

struct PictureInfo {
    std::string name;
    int width = 0;
    int height = 0;
    std::string preview;

    bool operator==(const PictureInfo&) const = default;
};

struct MaterialInfo {
    std::string name;
    stagekit::MaterialLook look;
    std::vector<std::string> pictures;
};

struct ModelDetails {
    GameFile file;
    std::size_t triangles = 0;
    std::size_t joints = 0;
    std::vector<PictureInfo> pictures;
    std::vector<MaterialInfo> materials;
};

[[nodiscard]] std::string nameOf(const GameFile& file);
[[nodiscard]] std::string stemOf(const GameFile& file);
[[nodiscard]] bool isPicture(const GameFile& file);
[[nodiscard]] GameFile withFolder(stagekit::GameData& game, const GameFile& file);

[[nodiscard]] stagekit::Model unpaintedModel(stagekit::GameData& game, const GameFile& file,
                                             const ModelEdit& edit,
                                             const std::filesystem::path& root);
bool addMarks(stagekit::Model& model, const ModelEdit& edit);
[[nodiscard]] stagekit::Bytes buildFile(stagekit::GameData& game, const GameFile& file,
                                        const ModelEdit& edit, const std::filesystem::path& root);
[[nodiscard]] ModelDetails readDetails(stagekit::GameData& game, const GameFile& file,
                                       const std::filesystem::path& previews);
void writeModelBlend(stagekit::GameData& game, const GameFile& file,
                     const std::filesystem::path& target);
void writePicture(stagekit::GameData& game, const GameFile& file, const std::string& name,
                  const std::filesystem::path& target);

}  // namespace stageforge
