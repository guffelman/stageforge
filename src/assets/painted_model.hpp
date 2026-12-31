#pragma once

#include <cstdint>
#include <set>
#include <string>

#include "scene/model_paint.hpp"
#include "stagekit/formats/archive.hpp"
#include "stagekit/formats/model.hpp"
#include "stagekit/formats/paint_material.hpp"

namespace stageforge {

struct GameChanges {
    std::set<std::string, std::less<>> recolored;
    bool addsWarp = false;
};

[[nodiscard]] std::uint64_t shapeMark(const stagekit::Model& model);
[[nodiscard]] GameChanges changesTo(const stagekit::Archive& archive, const std::string& file);
void applyPaint(stagekit::Model& model, const ModelPaint& paint, const GameChanges& changes);

}  // namespace stageforge
