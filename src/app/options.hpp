#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

#include "editor/gizmo.hpp"
#include "scene/lighting.hpp"

namespace stageforge {

struct Options {
    std::filesystem::path disc;
    std::filesystem::path projects = "stages";
    std::filesystem::path data;
    std::filesystem::path game;
    std::filesystem::path shot;
    std::string stage;
    std::string select;
    Tool tool = Tool::Move;
    float hour = kNoon;
    float seconds = 0;
    std::optional<unsigned> layer;
    std::optional<std::array<float, 2>> hover;
    std::optional<std::array<float, 5>> eye;
    bool create = false;
    bool solids = false;
    bool exportMod = false;
    bool play = false;

    [[nodiscard]] static Options parse(std::span<char*> arguments);
    [[nodiscard]] bool hidden() const { return exportMod || play || !shot.empty(); }
};

}  // namespace stageforge
