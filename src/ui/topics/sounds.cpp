#include <algorithm>
#include <cmath>
#include <memory>

#include "ui/open_file.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

const FileChoice kSound{"sound", FileChoice::Dialog::OpenOne, "Sounds",
                        typesOf({AssetKind::Sound})};
constexpr double kPositionStep = 0.05;

json soundMessage(const SoundEditor& sounds) {
    json out{{"type", "sound"}, {"sound", nullptr}, {"changed", json::array()}};
    for (const auto& [name, edit] : sounds.edits()) {
        out["changed"].push_back(name);
    }
    if (const SoundMade* shown = sounds.shown()) {
        const SoundEdit edit = sounds.current();
        json& sound = out["sound"] = {{"name", shown->name},
                                      {"source", edit.source},
                                      {"changed", sounds.edits().contains(shown->name)},
                                      {"seconds", shown->seconds},
                                      {"peaks", shown->peaks},
                                      {"loops", edit.loops},
                                      {"loudest", kLoudest},
                                      {"evenVolume", shown->evenVolume},
                                      {"problem", shown->problem}};
        for (const auto& [key, number] : kSoundNumbers) {
            sound[key] = edit.*number;
        }
        sound["to"] = edit.to > 0 ? std::min(edit.to, shown->seconds) : shown->seconds;
    }
    return out;
}

SoundEdit changed(SoundEdit edit, const json& in) {
    for (const auto& [key, number] : kSoundNumbers) {
        edit.*number = std::max(0.0, in.value(key, edit.*number));
    }
    edit.volume = std::min(edit.volume, kLoudest);
    edit.loops = in.value("loops", edit.loops);
    return edit;
}

}  // namespace

void addSounds(const UiPorts& ui, Editor& editor, SoundPlayer& player) {
    SoundEditor& sounds = editor.document().sounds();
    const auto wanted = std::make_shared<std::string>();
    ui.commands.add("openSound", [&](const json& in) {
        player.stop();
        sounds.open(in.at("name").get<std::string>());
        ui.feed.show("sound");
    });
    ui.commands.add("editSound",
                    [&](const json& in) { sounds.setEdit(changed(sounds.current(), in)); });
    ui.commands.add("loadSound", [&](const json&) {
        ui.picker.pick(kSound, [&](const fs::path& file) { sounds.load(file); });
    });
    ui.commands.add("addSound", [&](const json&) {
        ui.picker.pick(kSound, [&](const fs::path& file) {
            sounds.add(file);
            ui.feed.show("sound");
        });
    });
    ui.commands.add("exportSound", [&](const json&) {
        if (const auto file = sounds.exportSource()) {
            openFolder(file->parent_path());
        } else {
            ui.feed.say("Making a .wav file in the sounds folder of the project...");
        }
    });
    ui.commands.add("restoreSound", [&](const json&) { sounds.restore(); });
    ui.commands.add("playSound", [&](const json& in) {
        if (const SoundMade* shown = sounds.shown(); shown != nullptr && shown->result) {
            player.play(shown->result, in.at("at").get<double>() - sounds.current().from);
        }
    });
    ui.commands.add("hearSound", [&, wanted](const json& in) {
        *wanted = in.at("name").get<std::string>();
        player.stop();
        sounds.open(*wanted);
    });
    ui.commands.add("stopSound", [&](const json&) { player.stop(); });
    ui.feed.always([&, wanted] {
        const SoundMade* shown = sounds.shown();
        if (shown != nullptr && shown->name == *wanted && shown->result) {
            wanted->clear();
            player.play(shown->result, 0);
        }
        const std::optional<double> at = player.position();
        if (!sounds.isOpen() || (shown != nullptr && !shown->result)) {
            player.stop();
        } else if (at && shown != nullptr && player.sound() != shown->result.get()) {
            player.play(shown->result, *at);
        }
    });
    ui.feed.watch([&] { return sounds.revision(); }, [&] { return soundMessage(sounds); });
    ui.feed.watch([&] {
        json at;
        if (const auto position = player.position()) {
            at = std::round((*position + sounds.current().from) / kPositionStep) * kPositionStep;
        }
        return json{{"type", "heard"}, {"at", at}};
    });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] { return json{{"type", "sounds"}, {"names", editor.catalogue().sounds()}}; });
}

}  // namespace stageforge
