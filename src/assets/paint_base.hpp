#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/painted_model.hpp"
#include "scene/model_edit.hpp"
#include "scene/paint_shape.hpp"
#include "stagekit/import/file_time.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

enum class PaintView { Model, Colors, Alpha };
inline constexpr std::array<std::string_view, 3> kPaintViewNames{"model", "colors", "alpha"};
[[nodiscard]] inline PaintView readPaintView(std::string_view name) {
    return stagekit::fromName<PaintView>(kPaintViewNames, "view of the paint", name);
}
[[nodiscard]] constexpr std::string_view nameOf(PaintView value) {
    return kPaintViewNames[static_cast<std::size_t>(value)];
}

inline constexpr const char* kPaintKey = "paint";

struct PaintBase {
    GameFile file;
    ModelEdit edit;
    std::vector<stagekit::FileTime> times;
    stagekit::Model model;
    stagekit::Model colors;
    GameChanges changes;
    MeshData pictures;
    PaintSource source;
    std::string problem;
};

[[nodiscard]] PaintBase readPaintBase(stagekit::GameData& game, const GameFile& file,
                                      ModelEdit edit, const std::filesystem::path& root);
[[nodiscard]] ActorData paintedActor(const PaintBase& base, const ModelPaint& paint,
                                     PaintView view);

}  // namespace stageforge
