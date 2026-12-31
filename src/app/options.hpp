#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

#include "editor/gizmo.hpp"
#include "scene/view_quality.hpp"

namespace stageforge {

struct Options {
    std::filesystem::path disc;
    std::filesystem::path projects;
    std::filesystem::path data;
    std::filesystem::path game;
    std::filesystem::path shot;
    std::string stage;
    std::string select;
    Tool tool = Tool::Move;
    float seconds = 0;
    std::optional<float> hour;
    std::optional<Quality> quality;
    std::optional<int> scale;
    std::optional<unsigned> layer;
    std::optional<std::array<float, 2>> hover;
    std::optional<std::array<float, 5>> eye;
    bool create = false;
    bool solids = false;
    bool exportMod = false;
    bool play = false;

    [[nodiscard]] static Options parse(std::span<char*> arguments);
    [[nodiscard]] bool asksProject() const {
        return projects.empty() && stage.empty() && !create && !exportMod && !play;
    }
    [[nodiscard]] bool opensProject() const {
        return !projects.empty() && stage.empty() && !create && !hidden();
    }
    [[nodiscard]] bool hidden() const { return exportMod || play || !shot.empty(); }
};

}  // namespace stageforge
