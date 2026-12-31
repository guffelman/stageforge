#include "app/options.hpp"

#include <map>
#include <sstream>
#include <stdexcept>
#include <string_view>

#include "scene/level.hpp"
#include "stagekit/project/project_info.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kUsage =
    "usage: stageforge [DISC] [PROJECT] [--stage NAME | --new] [--projects PROJECT] [--shot "
    "FILE.png] "
    "[--select ACTOR] [--tool move|turn|scale] [--layer NUMBER] [--hour HOUR] [--seconds TIME] "
    "[--quality low|medium|high|extreme] [--scale PERCENT] "
    "[--hover X,Y] [--eye X,Y,Z,YAW,PITCH] [--solids] [--export] [--play] [--game PROGRAM] [--data "
    "FOLDER]\n";

template <std::size_t Count>
std::array<float, Count> numbers(std::string_view name, const std::string& text) {
    std::array<float, Count> out{};
    std::istringstream in(text);
    std::string part;
    for (float& value : out) {
        if (!std::getline(in, part, ',')) {
            stagekit::fail("{} needs {} numbers with commas between them\n{}", name, Count, kUsage);
        }
        value = std::stof(part);
    }
    return out;
}

float readHour(const std::string& text) {
    const float hour = std::stof(text);
    if (!(hour >= 0 && hour < 24)) {
        throw std::out_of_range("hour");
    }
    return hour;
}

unsigned readLayer(const std::string& text) {
    const unsigned long layer = std::stoul(text);
    if (layer >= level::kLayers.size()) {
        throw std::out_of_range("layer");
    }
    return static_cast<unsigned>(layer);
}

using Reader = void (*)(Options&, const std::string&);

const std::map<std::string_view, bool Options::*> kFlags{{"--new", &Options::create},
                                                         {"--solids", &Options::solids},
                                                         {"--export", &Options::exportMod},
                                                         {"--play", &Options::play}};

const std::map<std::string_view, Reader> kReaders{
    {"--projects", [](Options& out, const std::string& text) { out.projects = text; }},
    {"--data", [](Options& out, const std::string& text) { out.data = text; }},
    {"--game", [](Options& out, const std::string& text) { out.game = text; }},
    {"--shot", [](Options& out, const std::string& text) { out.shot = text; }},
    {"--stage", [](Options& out, const std::string& text) { out.stage = text; }},
    {"--select", [](Options& out, const std::string& text) { out.select = text; }},
    {"--tool", [](Options& out, const std::string& text) { out.tool = readTool(text); }},
    {"--layer", [](Options& out, const std::string& text) { out.layer = readLayer(text); }},
    {"--hour", [](Options& out, const std::string& text) { out.hour = readHour(text); }},
    {"--seconds", [](Options& out, const std::string& text) { out.seconds = std::stof(text); }},
    {"--quality", [](Options& out, const std::string& text) { out.quality = readQuality(text); }},
    {"--scale",
     [](Options& out, const std::string& text) { out.scale = readScale(std::stoi(text)); }},
    {"--hover",
     [](Options& out, const std::string& text) { out.hover = numbers<2>("--hover", text); }},
    {"--eye", [](Options& out, const std::string& text) { out.eye = numbers<5>("--eye", text); }},
};

}  // namespace

Options Options::parse(std::span<char*> arguments) {
    Options out;
    for (std::size_t index = 1; index < arguments.size(); ++index) {
        const std::string_view name = arguments[index];
        if (!name.starts_with("--")) {
            const bool isProject =
                std::filesystem::path(name).extension() == stagekit::kProjectExtension;
            (isProject ? out.projects : out.disc) = name;
            continue;
        }
        if (const auto flag = kFlags.find(name); flag != kFlags.end()) {
            out.*flag->second = true;
            continue;
        }
        const auto reader = kReaders.find(name);
        if (reader == kReaders.end()) {
            stagekit::fail("unknown option {}\n{}", name, kUsage);
        }
        ++index;
        if (index == arguments.size()) {
            stagekit::fail("{} needs a value\n{}", name, kUsage);
        }
        try {
            reader->second(out, arguments[index]);
        } catch (const std::logic_error&) {
            stagekit::fail("{} cannot be {}\n{}", name, arguments[index], kUsage);
        }
    }
    if (out.hidden() && out.stage.empty() && !out.create) {
        stagekit::fail("name a stage with --stage or make one with --new\n{}", kUsage);
    }
    return out;
}

}  // namespace stageforge
