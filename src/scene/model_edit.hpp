#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "courage/level/swaps.hpp"
#include "scene/level.hpp"
#include "scene/model_paint.hpp"
#include "stagekit/formats/material_look.hpp"

namespace stageforge {

struct MaterialEdit {
    std::optional<stagekit::AlphaMode> alpha;
    std::optional<bool> doubleSided;
    std::map<std::string, stagekit::Color> colors;
    bool hasEffect = false;

    [[nodiscard]] bool empty() const {
        return !alpha && !doubleSided && colors.empty() && !hasEffect;
    }
    bool operator==(const MaterialEdit&) const = default;
};

struct ModelEdit {
    std::string source;
    std::map<std::string, std::string> pictures;
    std::map<std::string, MaterialEdit> materials;
    SharedPaint paint;

    [[nodiscard]] bool empty() const {
        return source.empty() && pictures.empty() && materials.empty() && paint == nullptr;
    }
    bool operator==(const ModelEdit&) const = default;
};

using ModelEdits = std::map<GameFile, ModelEdit>;

inline constexpr std::string_view kModelEdits = "models.json";

[[nodiscard]] ModelEdits readModelEdits(const std::filesystem::path& file);
void writeModelEdits(const std::filesystem::path& file, const ModelEdits& edits);

}  // namespace stageforge
