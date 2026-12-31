#include "project/shaders.hpp"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>

#include "stagekit/formats/material_effect.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kFolder = "shaders";
constexpr std::string_view kOn = ".hlsl";
constexpr std::string_view kOff = ".hlsl.off";

std::optional<Shader> toShader(const fs::path& file) {
    const std::string name = file.filename().string();
    for (const std::string_view ending : {kOn, kOff}) {
        if (name.ends_with(ending) && name.size() > ending.size()) {
            return Shader{name.substr(0, name.size() - ending.size()), ending == kOn, file};
        }
    }
    return std::nullopt;
}

}  // namespace

const std::string& ShaderTexts::read(const fs::path& file) {
    const stagekit::FileTime changed = stagekit::fileTime(file);
    const std::uintmax_t size = fs::file_size(file);
    auto kept = kept_.find(file);
    if (kept == kept_.end() || kept->second.changed != changed || kept->second.size != size) {
        kept = kept_.insert_or_assign(file, Kept{changed, size, stagekit::readText(file)}).first;
    }
    return kept->second.text;
}

std::vector<Shader> shadersIn(const fs::path& root) {
    std::vector<Shader> out;
    for (const std::string_view group : {std::string_view(), stagekit::kMaterialEffects}) {
        const fs::path folder = root / kFolder / group;
        if (!fs::is_directory(folder)) {
            continue;
        }
        for (const auto& entry : fs::directory_iterator(folder)) {
            if (auto shader = toShader(entry.path())) {
                shader->name.insert(0, group);
                out.push_back(std::move(*shader));
            }
        }
    }
    std::ranges::sort(out, {}, &Shader::name);
    return out;
}

Shader findShader(const fs::path& root, const std::string& name) {
    const std::vector<Shader> shaders = shadersIn(root);
    const auto found = std::ranges::find(shaders, name, &Shader::name);
    if (found == shaders.end()) {
        stagekit::fail("there is no shader called {} any more", name);
    }
    return *found;
}

std::string shaderOf(std::string_view material) {
    return std::string(stagekit::kMaterialEffects) + stagekit::effectName(material);
}

Shader createEffect(const fs::path& root, std::string_view material, std::string_view text) {
    const std::string name = shaderOf(material);
    const std::vector<Shader> shaders = shadersIn(root);
    if (const auto found = std::ranges::find(shaders, name, &Shader::name);
        found != shaders.end()) {
        return *found;
    }
    const fs::path file = stagekit::safePath(root / kFolder, name + std::string(kOn));
    fs::create_directories(file.parent_path());
    stagekit::writeText(file, text);
    return {name, true, file};
}

Shader createShader(const fs::path& root, const std::string& title, std::string_view text) {
    const std::vector<Shader> shaders = shadersIn(root);
    const std::string base = stagekit::plainName(title, "shader");
    std::string name = base;
    for (int number = 2; std::ranges::count(shaders, name, &Shader::name) > 0; ++number) {
        name = std::format("{}_{}", base, number);
    }
    const fs::path file = stagekit::safePath(root / kFolder, name + std::string(kOn));
    fs::create_directories(file.parent_path());
    stagekit::writeText(file, text);
    return {name, true, file};
}

void turnShader(const Shader& shader, bool on) {
    if (shader.on != on) {
        const std::string name = fs::path(shader.name).filename().string();
        fs::rename(shader.file, shader.file.parent_path() / (name + std::string(on ? kOn : kOff)));
    }
}

}  // namespace stageforge
