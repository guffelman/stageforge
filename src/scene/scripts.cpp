#include "scene/scripts.hpp"

#include <algorithm>
#include <format>
#include <tuple>

#include "stagekit/utility/files.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

void createOnce(const fs::path& file, std::string_view text) {
    if (!fs::exists(file)) {
        fs::create_directories(file.parent_path());
        stagekit::writeText(file, text);
    }
}

}  // namespace

void sortPlaces(std::vector<stagekit::ScriptPlace>& places) {
    std::ranges::stable_sort(places, {}, [](const stagekit::ScriptPlace& place) {
        return std::tuple(place.script, place.position.x, place.position.y, place.position.z);
    });
}

fs::path scriptFile(const fs::path& folder, std::string_view name) {
    return stagekit::safePath(folder / "scripts", std::string(name) + ".luau");
}

std::vector<std::string> scriptsIn(const fs::path& folder) {
    std::vector<std::string> out;
    if (!fs::is_directory(folder / "scripts")) {
        return out;
    }
    for (const auto& entry : fs::directory_iterator(folder / "scripts")) {
        if (entry.path().extension() == ".luau") {
            out.push_back(entry.path().stem().string());
        }
    }
    std::ranges::sort(out);
    return out;
}

std::string createScript(const fs::path& folder, const std::string& title, std::string_view text) {
    const std::string base = plainName(title, "script");
    std::string name = base;
    for (int number = 2; name == kStageScript || fs::exists(scriptFile(folder, name)); ++number) {
        name = std::format("{}_{}", base, number);
    }
    fs::create_directories(folder / "scripts");
    stagekit::writeText(scriptFile(folder, name), text);
    return name;
}

void createStageScript(const fs::path& folder, std::string_view text) {
    createOnce(scriptFile(folder, kStageScript), text);
}

void createActorScript(const fs::path& folder, const std::string& actor, std::string_view text) {
    createOnce(scriptFile(folder, actor), text);
}

}  // namespace stageforge
