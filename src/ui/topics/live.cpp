#include "ui/topics/topics.hpp"

#include <array>
#include <string_view>

#include "stagekit/framework/option_json.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::array<std::string_view, 3> kLinkStates{"off", "connecting", "connected"};

json playerMessage(const stagekit::LiveGame& game) {
    if (!game.status) {
        return {{"type", "player"}, {"status", nullptr}};
    }
    const auto& [numbers, items, wolf] = *game.status;
    return {{"type", "player"},
            {"status", {{"numbers", numbers}, {"items", items}, {"wolf", wolf}}}};
}

json flagsMessage(const stagekit::LiveGame& game) {
    if (!game.flags) {
        return {{"type", "flags"}, {"flags", nullptr}};
    }
    const auto& [events, switches, room] = *game.flags;
    return {{"type", "flags"},
            {"flags", {{"events", events}, {"switches", switches}, {"room", room}}}};
}

json fieldsMessage(const stagekit::LiveGame& game) {
    if (!game.fields) {
        return {{"type", "fields"}, {"fields", nullptr}};
    }
    json values = json::array();
    for (const auto& [part, fields] : game.fields->parts) {
        for (const auto& [name, value] : fields) {
            values.push_back({{"name", name}, {"value", value}});
        }
    }
    return {{"type", "fields"},
            {"fields", {{"type", game.fields->type}, {"values", std::move(values)}}}};
}

json scriptsMessage(const stagekit::LiveGame& game) {
    json scripts = json::array();
    if (game.scripts) {
        for (const auto& [name, values] : game.scripts->list) {
            json shown = json::array();
            for (const auto& [key, value, fixed] : values) {
                shown.push_back(
                    {{"name", key}, {"value", stagekit::optionToJson(value)}, {"fixed", fixed}});
            }
            scripts.push_back({{"name", name}, {"values", std::move(shown)}});
        }
    }
    return {{"type", "liveScripts"},
            {"id", game.scripts ? game.scripts->id : 0},
            {"scripts", std::move(scripts)}};
}

json testsMessage(const stagekit::LiveGame& game) {
    if (!game.tests) {
        return {{"type", "tests"}, {"run", nullptr}};
    }
    json results = json::array();
    for (const auto& [name, problem] : game.tests->list) {
        results.push_back({{"name", name}, {"problem", problem}});
    }
    return {{"type", "tests"},
            {"run",
             {{"script", game.tests->script},
              {"done", game.tests->done},
              {"results", std::move(results)}}}};
}

json costsMessage(const std::vector<stagekit::LiveCost>& costs) {
    json out = json::array();
    for (const auto& [name, seconds, slowest, calls] : costs) {
        out.push_back(
            {{"name", name}, {"seconds", seconds}, {"slowest", slowest}, {"calls", calls}});
    }
    return out;
}

json profileMessage(const stagekit::LiveGame& game) {
    if (!game.profile) {
        return {{"type", "profile"}, {"profile", nullptr}};
    }
    const stagekit::LiveProfile& profile = *game.profile;
    return {{"type", "profile"},
            {"profile",
             {{"frames", profile.frames},
              {"seconds", profile.seconds},
              {"slowest", profile.slowest},
              {"parts", costsMessage(profile.parts)},
              {"actors", costsMessage(profile.actors)},
              {"scripts", costsMessage(profile.scripts)}}}};
}

json liveMessage(const LiveStage& live, const stagekit::GameLink& link) {
    return {{"type", "live"},
            {"connected", link.connected()},
            {"here", live.active()},
            {"stage", link.game().stage},
            {"camera", nameOf(live.camera().mode())},
            {"frozen", live.frozen()},
            {"profiling", link.game().profiling},
            {"recording", link.game().recording},
            {"reason", link.game().pauseReason},
            {"canKeep", live.canKeepPlace()}};
}

json worldMessage(const LiveWorld& world) {
    return {{"type", "liveWorld"},
            {"state", kLinkStates[static_cast<std::size_t>(world.state())]},
            {"here", world.active()},
            {"camera", nameOf(world.mode())},
            {"steers", world.can(stagekit::GameAbility::Camera)},
            {"places", world.can(stagekit::GameAbility::Player)},
            {"frozen", world.frozen()},
            {"pace", world.pace()},
            {"strangeWeather", world.strangeWeather()},
            {"freezes", world.can(stagekit::GameAbility::Freeze)},
            {"advances", world.can(stagekit::GameAbility::Advance)},
            {"leftOut", world.leftOut()},
            {"waits", world.edits().waiting()},
            {"refusal", world.edits().refusal()}};
}

}  // namespace

void addLive(const UiPorts& ui, Playtest& playtest, LiveStage& live, LiveWorld& world) {
    ui.commands.add("connectGame", [&](const json&) {
        playtest.connect();
        if (world.state() == RunningLink::State::Off) {
            ui.feed.say("Waiting for the game. If it is already open, open its mods menu once");
        }
    });
    ui.commands.add("liveCamera", [&](const json& in) {
        live.camera().setMode(readCameraMode(in.at("camera").get<std::string>()));
    });
    ui.commands.add("worldCamera", [&](const json& in) {
        world.setMode(readCameraMode(in.at("camera").get<std::string>()));
    });
    ui.commands.add("placeInWorld", [&](const json&) { world.placePlayer(); });
    ui.commands.add("freezeWorld", [&](const json& in) { world.freeze(in.at("on").get<bool>()); });
    ui.commands.add("advanceWorld", [&](const json&) { world.advance(); });
    ui.commands.add("leaveGame", [&](const json&) { playtest.running().disconnect(); });
    ui.commands.add("freeze", [&](const json& in) { live.freeze(in.at("on").get<bool>()); });
    ui.commands.add("advance", [&](const json&) { playtest.link().advance(); });
    ui.commands.add("playInGame", [&](const json& in) {
        playtest.link().playSound(in.at("number").get<std::uint32_t>());
    });
    ui.commands.add("setLiveValue", [&](const json& in) {
        playtest.link().setScriptValue(
            in.at("id").get<std::uint32_t>(), in.at("script").get<std::string>(),
            in.at("name").get<std::string>(), stagekit::readOptionValue(in.at("value")));
    });
    ui.commands.add("profile",
                    [&](const json& in) { playtest.link().profile(in.at("on").get<bool>()); });
    ui.commands.add("runTests", [&](const json& in) {
        playtest.requireConnected("tests run in the game");
        playtest.link().runTests(in.at("script").get<std::string>(),
                                 in.at("names").get<std::vector<std::string>>());
    });
    ui.commands.add("setNumber", [&](const json& in) {
        playtest.link().setNumber(in.at("name").get<std::string>(), in.at("value").get<unsigned>());
    });
    ui.commands.add("setItem", [&](const json& in) {
        playtest.link().setItem(in.at("slot").get<unsigned>(), in.at("item").get<std::uint8_t>());
    });
    ui.commands.add("setFlag", [&](const json& in) {
        playtest.link().setFlag(in.at("flag").get<std::uint16_t>(), in.at("on").get<bool>());
    });
    ui.commands.add("setSwitch", [&](const json& in) {
        playtest.link().setSwitch(in.at("number").get<unsigned>(), in.at("room").get<int>(),
                                  in.at("on").get<bool>());
    });
    ui.commands.add("setField", [&](const json& in) {
        playtest.link().setField(in.at("name").get<std::string>(),
                                 in.at("value").get<std::string>());
    });
    ui.commands.add("transform", [&](const json&) { playtest.link().transform(); });
    ui.commands.add("placePlayer", [&](const json&) { live.placePlayer(); });
    ui.commands.add("keepPlace", [&](const json&) { live.keepPlace(); });
    const stagekit::LiveGame& game = playtest.link().game();
    const auto heard = [&] { return game.stateHeard; };
    ui.feed.watch(heard, [&] { return playerMessage(game); });
    ui.feed.watch(heard, [&] { return flagsMessage(game); });
    ui.feed.watch(heard, [&] { return fieldsMessage(game); });
    ui.feed.watch(heard, [&] { return scriptsMessage(game); });
    ui.feed.watch(heard, [&] { return testsMessage(game); });
    ui.feed.watch([&] { return game.profilesHeard; }, [&] { return profileMessage(game); });
    ui.feed.watch([&] { return liveMessage(live, playtest.link()); });
    ui.feed.watch([&] { return worldMessage(world); });
}

}  // namespace stageforge
