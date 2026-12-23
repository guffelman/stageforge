#include "scene/exit_json.hpp"

#include <nlohmann/json.hpp>
#include <string_view>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kNameLetters =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_";
constexpr std::size_t kNameSize = 8;

std::string readStage(const nlohmann::json& in) {
    auto name = in.get<std::string>();
    if (name.size() > kNameSize || name.find_first_not_of(kNameLetters) != std::string::npos) {
        stagekit::fail("\"{}\" is not the name of a stage", name);
    }
    return name;
}

}  // namespace

nlohmann::json exitToJson(const stagekit::ExitRecord& exit) {
    return {{"stage", exit.stage},        {"room", exit.room},   {"spawn", exit.spawn},
            {"hour", exit.hour},          {"layer", exit.layer}, {"fade", exit.fade},
            {"fadeSpeed", exit.fadeSpeed}};
}

stagekit::ExitRecord readExit(const nlohmann::json& in) {
    const auto number = [&](const char* key) { return in.at(key).get<std::uint8_t>(); };
    return {.stage = readStage(in.at("stage")),
            .spawn = number("spawn"),
            .room = number("room"),
            .hour = number("hour"),
            .layer = number("layer"),
            .fade = number("fade"),
            .fadeSpeed = number("fadeSpeed")};
}

}  // namespace stageforge
