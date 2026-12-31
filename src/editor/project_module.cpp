#include "editor/project_module.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>

#include "play/play_settings.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {

std::string moduleOf(const level::Project& project) {
    if (!project.info().game.empty()) {
        return project.info().game;
    }
    const std::filesystem::path played = project.playFolder() / kPlaySettings;
    if (!std::filesystem::is_regular_file(played)) {
        return {};
    }
    try {
        return stagekit::parseJson(stagekit::readText(played)).at("framework").get<std::string>();
    } catch (const std::exception& error) {
        std::cerr << played.string() << ": " << error.what() << '\n';
        return {};
    }
}

}  // namespace stageforge
