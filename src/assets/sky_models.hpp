#pragma once

#include <optional>

#include "assets/room_mesh.hpp"

namespace stageforge {

struct SkyData {
    MeshData dome;
    MeshData haze;
    MeshData clouds;
    std::optional<MeshData> sun;
};

[[nodiscard]] bool hasSky(const stagekit::Archive& archive);
[[nodiscard]] SkyData readSky(const stagekit::Archive& archive);
[[nodiscard]] std::optional<SkyData> loadSky(stagekit::GameData& game, const std::string& stage);

}  // namespace stageforge
