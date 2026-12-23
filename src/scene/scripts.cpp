#include "scene/scripts.hpp"

#include <algorithm>
#include <format>

#include "stagekit/utility/files.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

std::string scriptName(const std::string& title) {
    std::string out;
    for (const char c : title) {
        const bool digit = c >= '0' && c <= '9';
        const char lower = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        if ((lower >= 'a' && lower <= 'z') || (digit && !out.empty())) {
            out += lower;
        } else if (!out.empty() && out.back() != '_') {
            out += '_';
        }
    }
    return out.empty() ? "script" : out;
}

}  // namespace

fs::path scriptFile(const fs::path& folder, std::string_view name) {
    return safePath(folder / "scripts", std::string(name) + ".luau");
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
    const std::string base = scriptName(title);
    std::string name = base;
    for (int number = 2; name == kStageScript || fs::exists(scriptFile(folder, name)); ++number) {
        name = std::format("{}_{}", base, number);
    }
    fs::create_directories(folder / "scripts");
    stagekit::writeText(scriptFile(folder, name), text);
    return name;
}

void createStageScript(const fs::path& folder, std::string_view text) {
    const fs::path file = scriptFile(folder, kStageScript);
    if (!fs::exists(file)) {
        fs::create_directories(folder / "scripts");
        stagekit::writeText(file, text);
    }
}

}  // namespace stageforge
