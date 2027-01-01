#pragma once

#include <filesystem>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>

namespace stageforge {

struct ProjectPart {
    std::string name;
    nlohmann::json empty;
    std::function<void(const nlohmann::json&)> check;
    std::function<bool(const nlohmann::json&)> isEmpty;

    [[nodiscard]] std::string file() const { return name + ".json"; }
};

[[nodiscard]] nlohmann::json readPart(const ProjectPart& part, const std::filesystem::path& root);
void writePart(const ProjectPart& part, const std::filesystem::path& root,
               const nlohmann::json& held);

}  // namespace stageforge
