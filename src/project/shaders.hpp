#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace stageforge {

struct Shader {
    std::string name;
    bool on = true;
    std::filesystem::path file;
};

[[nodiscard]] std::vector<Shader> shadersIn(const std::filesystem::path& root);
[[nodiscard]] Shader findShader(const std::filesystem::path& root, const std::string& name);
[[nodiscard]] Shader createShader(const std::filesystem::path& root, const std::string& title,
                                  std::string_view text);
[[nodiscard]] std::string shaderOf(std::string_view material);
[[nodiscard]] Shader createEffect(const std::filesystem::path& root, std::string_view material,
                                  std::string_view text);
void turnShader(const Shader& shader, bool on);

}  // namespace stageforge
