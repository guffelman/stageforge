#include <cmath>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "stagekit/import/creature.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr double kFinest = 1000;

double neat(double value) { return std::round(value * kFinest) / kFinest; }

std::vector<MoveEdit> readEdits(const json& in) {
    const auto move = in.at("move").get<std::string>();
    const json& swing = in.at("swing");
    const auto at = swing.is_null() ? std::nullopt : std::optional(swing.get<std::size_t>());
    std::vector<MoveEdit> out;
    for (const auto& [name, value] : in.at("values").items()) {
        out.push_back({{move, at, name}, value.get<double>()});
    }
    return out;
}

json moveJson(const stagekit::CreatureMove& move, const stagekit::Creature* creature) {
    json numbers = json::object();
    for (const auto& [name, value] : move.numbers) {
        numbers[name] = neat(value);
    }
    json swings = json::array();
    for (const auto& [from, to, usesBlade] : move.swings) {
        swings.push_back({{"from", neat(from)}, {"to", neat(to)}, {"usesBlade", usesBlade}});
    }
    const bool hasClip =
        creature == nullptr || creature->motions.contains(stagekit::plainName(move.name));
    return {{"name", move.name},
            {"stands", neat(move.stands)},
            {"numbers", std::move(numbers)},
            {"swings", std::move(swings)},
            {"hasClip", hasClip}};
}

json soundsJson(const std::vector<stagekit::SoundMoment>& moments) {
    json out = json::array();
    for (const auto& [name, isVoice, sounds] : moments) {
        out.push_back({{"name", name}, {"isVoice", isVoice}, {"sounds", sounds}});
    }
    return out;
}

json clipsJson(const stagekit::Creature* creature) {
    json out = json::array();
    if (creature != nullptr) {
        for (const auto& [name, frames] : creature->motions) {
            out.push_back(name);
        }
    }
    return out;
}

json movesMessage(const MoveTable& table) {
    json moves = json::array();
    for (const stagekit::CreatureMove& move : table.moves().moves) {
        moves.push_back(moveJson(move, table.creature().get()));
    }
    const Object* const object = table.object();
    return {{"type", "moves"},
            {"object", object == nullptr ? json() : json(object->id)},
            {"loading", object != nullptr && table.creature() == nullptr},
            {"problem", table.problem()},
            {"reach", table.moves().reach},
            {"moves", std::move(moves)},
            {"sounds", soundsJson(table.sounds())},
            {"clips", clipsJson(table.creature().get())}};
}

json bladeMessage(const MovePreview& preview) {
    json reach = json::array();
    json height = json::array();
    for (const level::BladeFrame& frame : preview.blades()) {
        if (!frame.points.empty()) {
            reach.push_back(std::round(frame.reach));
            height.push_back(std::round(frame.lowest));
        }
    }
    return {{"type", "blade"},
            {"move", preview.move()},
            {"frames", preview.blades().size()},
            {"reach", std::move(reach)},
            {"height", std::move(height)}};
}

}  // namespace

void addMoves(const UiPorts& ui, Editor& editor) {
    ui.commands.add("openMoves",
                    [&](const json& in) { editor.moves().open(in.at("id").get<ObjectId>()); });
    ui.commands.add("closeMoves", [&](const json&) {
        editor.movePreview().stop();
        editor.moves().close();
    });
    ui.commands.add("chooseMove", [&](const json& in) {
        editor.movePreview().choose(in.at("move").get<std::string>());
    });
    ui.commands.add("playMove",
                    [&](const json& in) { editor.movePreview().play(in.at("on").get<bool>()); });
    ui.commands.add("seekMove",
                    [&](const json& in) { editor.movePreview().seek(in.at("at").get<float>()); });
    ui.commands.add("editMove", [&](const json& in) { editor.moves().edit(readEdits(in)); });
    ui.commands.add("setMomentSounds", [&](const json& in) {
        editor.moves().setSounds({in.at("name").get<std::string>(), in.at("isVoice").get<bool>(),
                                  in.at("sounds").get<std::vector<std::string>>()});
    });
    ui.feed.always([&] { editor.moves().watch(); });
    ui.feed.watch([&] { return editor.moves().revision(); },
                  [&] { return movesMessage(editor.moves()); });
    ui.feed.watch([&] { return editor.movePreview().revision(); },
                  [&] { return bladeMessage(editor.movePreview()); });
    ui.feed.watch(
        [&] {
            const MovePreview& preview = editor.movePreview();
            return std::tuple(preview.frame(), preview.isPlaying());
        },
        [&] {
            const MovePreview& preview = editor.movePreview();
            return json{{"type", "moveFrame"},
                        {"frame", preview.frame()},
                        {"playing", preview.isPlaying()}};
        });
}

}  // namespace stageforge
