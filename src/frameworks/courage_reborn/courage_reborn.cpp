#include "frameworks/courage_reborn/courage_reborn.hpp"

#include <cstdlib>
#include <format>

#include "frameworks/courage_reborn/mod_files.hpp"
#include "frameworks/courage_reborn/script_templates.hpp"
#include "frameworks/courage_reborn/start_mod.hpp"
#include "stagekit/game/settings.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kUserData = "Linifadomra/CourageReborn";
constexpr std::string_view kBundleProgram = "Contents/MacOS/CourageReborn";
constexpr std::string_view kGameFiles = "game_data";
constexpr std::string_view kErrorMark = "[error] ";
constexpr std::string_view kLuauMark = "[luau] ";
constexpr std::string_view kNotLoadedMark = " was not loaded: ";

fs::path homeFolder() {
    const char* home = std::getenv("HOME");
    return home != nullptr ? fs::path(home) : fs::path();
}

#if defined(__APPLE__)
constexpr std::string_view kApplicationData = "Library/Application Support";

fs::path userData() { return homeFolder() / kApplicationData / kUserData; }
fs::path dataIn(const fs::path& home) { return home / kApplicationData / kUserData; }

std::map<std::string, std::string> gameEnvironment(const fs::path& home) {
    return {{"HOME", home.string()}, {"CFFIXED_USER_HOME", home.string()}};
}
#elif defined(_WIN32)
fs::path userData() { return {}; }
fs::path dataIn(const fs::path&) {
    stagekit::fail(
        "Courage Reborn always uses your real saves and mods on Windows, so Play is off there. "
        "The exported mod still works");
}
std::map<std::string, std::string> gameEnvironment(const fs::path&) { return {}; }
#else
fs::path userData() {
    const char* data = std::getenv("XDG_DATA_HOME");
    if (data != nullptr && *data != '\0') {
        return fs::path(data) / kUserData;
    }
    return homeFolder() / ".local/share" / kUserData;
}
fs::path dataIn(const fs::path& home) { return home / kUserData; }

std::map<std::string, std::string> gameEnvironment(const fs::path& home) {
    return {{"XDG_DATA_HOME", home.string()}};
}
#endif

void configure(const fs::path& data) {
    const fs::path file = data / "config.ini";
    stagekit::GameSettings settings =
        stagekit::readGameSettings(fs::exists(file) ? file : userData() / "config.ini");
    settings["paths"] = {{"data_path", data.string()}, {"game_folder", std::string(kGameFiles)}};
    settings["game"]["play_style_chosen"] = "1";
    settings["game"]["creact_mode"] = "2";
    for (const char* skip : {"intro_skip", "display_skip", "title_skip"}) {
        settings["qol"][skip] = "1";
    }
    stagekit::writeGameSettings(file, settings);
}

}  // namespace

Frameworks builtInFrameworks() {
    Frameworks out;
    out.push_back(std::make_unique<CourageReborn>());
    return out;
}

ScriptTemplates CourageReborn::templates() const {
    return {courage::kActorTemplate, courage::kStageTemplate};
}

void CourageReborn::writeMod(const Mod& mod, const fs::path& folder) const {
    courage::writeMod(mod, folder);
}

std::vector<fs::path> CourageReborn::defaultPaths() const {
#ifdef __APPLE__
    return {"/Applications/CourageReborn.app", "/Applications/Courage Reborn.app",
            homeFolder() / "Applications/CourageReborn.app"};
#else
    return {};
#endif
}

fs::path CourageReborn::findProgram(const fs::path& chosen) const {
    const fs::path program = fs::is_directory(chosen) ? chosen / kBundleProgram : chosen;
    if (!fs::is_regular_file(program)) {
        stagekit::fail("{} is not Courage Reborn", chosen.string());
    }
    return fs::absolute(program);
}

stagekit::Command CourageReborn::prepare(const Launch& launch) const {
    const fs::path home = fs::absolute(launch.home);
    const fs::path data = dataIn(home);
    if (launch.disc.empty() && !fs::is_directory(data / kGameFiles)) {
        stagekit::fail("open stageforge with your game disc once, Courage Reborn needs its files");
    }
    const fs::path mods = data / "mods";
    fs::remove_all(mods);
    for (const fs::path& other : launch.otherMods) {
        courage::installMod(other, mods);
    }
    writeMod(launch.mod, mods / courage::modId(launch.mod));
    courage::writeStartMod(launch.mod.stage, launch.start, mods);
    configure(data);
    stagekit::Command command;
    command.program = launch.program.string();
    command.environment = gameEnvironment(home);
    if (!launch.disc.empty()) {
        command.arguments = {"--disc", fs::canonical(launch.disc).string()};
    }
    return command;
}

std::optional<Report> CourageReborn::parseLog(std::string_view line) const {
    if (line.ends_with(std::format("[{}] arrived", courage::kStartMod))) {
        return Report{Report::Kind::Arrived, {}};
    }
    const std::size_t error = line.find(kErrorMark);
    if (error != std::string_view::npos) {
        std::string_view text = line.substr(error + kErrorMark.size());
        if (text.starts_with(kLuauMark)) {
            return Report{Report::Kind::Problem, std::string(text.substr(kLuauMark.size()))};
        }
        if (text.starts_with("[Stageforge")) {
            return Report{Report::Kind::Problem, std::string(text.substr(text.find(']') + 2))};
        }
    }
    if (line.find(kNotLoadedMark) != std::string_view::npos) {
        return Report{Report::Kind::Problem, std::string(line.substr(line.rfind("] ") + 2))};
    }
    return std::nullopt;
}

}  // namespace stageforge
