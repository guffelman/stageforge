#include "ui/topics/topics.hpp"

#include "ui/open_file.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

const FileChoice kMotion{"motion", FileChoice::Dialog::OpenOne, "Animations",
                         typesOf({AssetKind::Motion, AssetKind::Model})};

json clipItem(const ClipInfo& clip, const Animations& animations) {
    const Swaps& swaps = animations.swaps();
    const auto swap = swaps.find(clip.name);
    const stagekit::Playback playback = animations.playback(clip);
    return {{"archive", clip.name.archive},
            {"file", clip.name.file},
            {"frames", playback.frames},
            {"loops", playback.loops},
            {"source", swap != swaps.end() ? json(swap->second.source) : json(nullptr)}};
}

json clipsMessage(const Animations& animations, const std::string& key) {
    json out{
        {"type", "clips"},          {"clips", json::array()}, {"playing", nullptr},
        {"default", nullptr},       {"changed", false},       {"motion", ""},
        {"motions", json::array()},
    };
    const Animations::Actor* actor = animations.find(key);
    if (actor == nullptr) {
        return out;
    }
    const Swaps& swaps = animations.swaps();
    for (const ClipInfo& clip : actor->clips) {
        out["clips"].push_back(clipItem(clip, animations));
    }
    out["playing"] = actor->clip.path();
    out["default"] = actor->defaultClip.path();
    out["changed"] = swaps.contains(actor->defaultClip);
    if (const auto swap = swaps.find(actor->clip); swap != swaps.end()) {
        out["motion"] = swap->second.motion;
        out["motions"] = animations.motions(actor->clip);
    }
    return out;
}

}  // namespace

void addAnimations(const UiPorts& ui, Editor& editor) {
    Animations& animations = editor.document().animations();
    ui.commands.add("play", [&](const json& in) {
        editor.playClip({in.at("archive").get<std::string>(), in.at("file").get<std::string>()});
    });
    ui.commands.add("animate", [&](const json&) {
        if (const auto file = animations.edit(editor.selection().modelKey())) {
            openBlender(*file);
        } else {
            ui.feed.say("Making a Blender file...");
        }
    });
    ui.commands.add("replaceClip", [&](const json&) {
        ui.picker.pick(kMotion, [&](const std::filesystem::path& file) {
            animations.replace(editor.selection().modelKey(), file);
        });
    });
    ui.commands.add("chooseMotion", [&](const json& in) {
        animations.chooseMotion(editor.selection().modelKey(), in.at("name").get<std::string>());
    });
    ui.commands.add("makeDefault",
                    [&](const json&) { animations.makeDefault(editor.selection().modelKey()); });
    ui.commands.add("restoreDefault",
                    [&](const json&) { animations.restoreDefault(editor.selection().modelKey()); });
    ui.commands.add("restoreClip",
                    [&](const json&) { animations.restore(editor.selection().modelKey()); });
    ui.feed.always([&] {
        if (const ActorModel* model = editor.selection().model()) {
            animations.listClips(*model);
        }
    });
    ui.feed.watch([&] { return std::pair(animations.revision(), editor.selection().modelKey()); },
                  [&] { return clipsMessage(animations, editor.selection().modelKey()); });
}

}  // namespace stageforge
