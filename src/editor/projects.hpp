#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "scene/stage_light.hpp"

namespace stageforge {

inline constexpr const char* kModFolder = "mod";

class Projects {
public:
    explicit Projects(std::filesystem::path root, std::filesystem::path shapes = {},
                      StageLight firstLight = {});

    [[nodiscard]] const std::filesystem::path& root() const { return root_; }
    [[nodiscard]] std::filesystem::path folder(const std::string& stage) const;
    [[nodiscard]] std::vector<std::string> customStages() const;
    [[nodiscard]] std::vector<std::filesystem::path> modsBeside(const std::string& stage) const;
    [[nodiscard]] std::string create() const;
    [[nodiscard]] const StageLight& firstLight() const { return firstLight_; }
    std::filesystem::path addShape(const std::string& stage, std::string_view file) const;
    void addPaints(const std::string& stage) const;

private:
    std::filesystem::path root_;
    std::filesystem::path shapes_;
    StageLight firstLight_;
};

}  // namespace stageforge
