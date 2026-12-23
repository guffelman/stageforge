#include "scene/exit_json.hpp"

#include <nlohmann/json.hpp>

namespace stageforge {

nlohmann::json exitToJson(const stagekit::ExitRecord& exit) {
    return {{"stage", exit.stage},        {"room", exit.room},   {"spawn", exit.spawn},
            {"hour", exit.hour},          {"layer", exit.layer}, {"fade", exit.fade},
            {"fadeSpeed", exit.fadeSpeed}};
}

stagekit::ExitRecord readExit(const nlohmann::json& in) {
    const auto number = [&](const char* key) { return in.at(key).get<std::uint8_t>(); };
    return {.stage = in.at("stage").get<std::string>(),
            .spawn = number("spawn"),
            .room = number("room"),
            .hour = number("hour"),
            .layer = number("layer"),
            .fade = number("fade"),
            .fadeSpeed = number("fadeSpeed")};
}

}  // namespace stageforge
