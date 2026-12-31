#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>
#include <tuple>

#include "stagekit/utility/error.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kDarkSteps = 20;
constexpr std::string_view kObjects = "/res/Object/";

ShotId readShot(const json& in) {
    return {in.at("number").get<unsigned>(), in.at("shot").get<std::size_t>()};
}

ShotEnd readEnd(const json& in) { return {readShot(in), in.at("end") == "to"}; }

stagekit::Cutscene sceneHere(Editor& editor, unsigned number) {
    stagekit::Cutscene scene = editor.document().cutscenes().scene(number);
    if (scene.stage != editor.scene().stage()) {
        stagekit::fail("open {} first, this cutscene plays there", scene.stage);
    }
    return scene;
}

json clipItems(const Animations& animations, const std::string& key) {
    json out = json::array();
    const Animations::Actor* actor = animations.find(key);
    if (actor == nullptr) {
        return out;
    }
    for (const ClipInfo& clip : actor->clips) {
        if (clip.name.archive.starts_with(kObjects)) {
            out.push_back({{"archive", clip.name.archive},
                           {"file", clip.name.file},
                           {"entry", clip.entry},
                           {"loops", animations.playback(clip).loops}});
        }
    }
    return out;
}

struct CastMember {
    stagekit::CastPart part;
    const Object* object = nullptr;
};

std::vector<CastMember> castHere(Editor& editor) {
    std::vector<CastMember> out;
    for (const stagekit::Cutscene& scene : editor.document().cutscenes().scenes()) {
        if (scene.stage != editor.scene().stage()) {
            continue;
        }
        const auto parts = scene.shots | std::views::transform(&stagekit::Shot::cast);
        for (const stagekit::CastPart& part : parts | std::views::join) {
            const Object* object = findCast(editor.scene(), part);
            if (object != nullptr &&
                std::ranges::find(out, object, &CastMember::object) == out.end()) {
                out.push_back({part, object});
            }
        }
    }
    return out;
}

json castMessage(Editor& editor) {
    json members = json::array();
    Animations& animations = editor.document().animations();
    for (const auto& [part, object] : castHere(editor)) {
        json clips = json::array();
        if (const ActorModel* model = editor.modelOf(*object)) {
            animations.listClips(*model);
            clips = clipItems(animations, model->key);
        }
        members.push_back({{"id", object->id},
                           {"actor", part.actor},
                           {"home", {part.home.x, part.home.y, part.home.z}},
                           {"clips", std::move(clips)}});
    }
    return {{"type", "cast"}, {"members", std::move(members)}};
}

json previewMessage(Editor& editor) {
    json shown;
    if (const auto now = editor.preview().shown()) {
        shown = {{"number", now->number},
                 {"shot", now->shot},
                 {"text", now->text},
                 {"dark", std::round(now->dark * kDarkSteps) / kDarkSteps}};
    }
    return {{"type", "preview"},
            {"shown", std::move(shown)},
            {"zoomed", editor.navigator().camera().lens() != kUsualLens}};
}

}  // namespace

void addCutscenes(const UiPorts& ui, Editor& editor, LiveStage& live) {
    CutsceneEditor& scenes = editor.document().cutscenes();
    ui.commands.add("newCutscene", [&](const json& in) {
        if (!editor.document().isOpen()) {
            stagekit::fail("open the stage of the cutscene first");
        }
        scenes.add(in.at("name").get<std::string>(), in.at("number").get<unsigned>(),
                   editor.scene().stage(), editor.navigator().seen());
    });
    ui.commands.add("addShot", [&](const json& in) {
        const auto number = in.at("number").get<unsigned>();
        (void)sceneHere(editor, number);
        scenes.addShot(number, editor.navigator().seen());
    });
    ui.commands.add("takeView", [&](const json& in) {
        const ShotEnd end = readEnd(in);
        (void)sceneHere(editor, end.id.number);
        scenes.setView(end, editor.navigator().seen());
    });
    ui.commands.add("takeSpot", [&](const json& in) {
        const ShotId id = readShot(in);
        (void)sceneHere(editor, id.number);
        const StartPoint spot = editor.navigator().spotAhead();
        const float yaw = std::atan2(spot.facing.x, spot.facing.z);
        const auto part =
            in.contains("part") ? std::optional(in.at("part").get<std::size_t>()) : std::nullopt;
        scenes.setSpot(id, part, in.at("move").get<std::string>(), spot.position,
                       yaw * 180 / std::numbers::pi_v<float>);
    });
    ui.commands.add("addToCast", [&](const json& in) {
        const ShotId shot = readShot(in);
        (void)sceneHere(editor, shot.number);
        const Object* object = editor.scene().find(in.at("id").get<ObjectId>());
        if (object == nullptr) {
            stagekit::fail("this object is gone");
        }
        scenes.addToCast(shot, *object);
    });
    ui.commands.add("showView", [&](const json& in) {
        const auto [id, last] = readEnd(in);
        const stagekit::Shot shot = sceneHere(editor, id.number).shots.at(id.shot);
        editor.preview().stop();
        live.camera().setMode(CameraMode::Free);
        editor.navigator().look(last ? shot.to.value_or(shot.from) : shot.from);
    });
    ui.commands.add("previewScene", [&](const json& in) {
        live.camera().setMode(CameraMode::Free);
        editor.preview().play(sceneHere(editor, in.at("number").get<unsigned>()));
    });
    ui.commands.add("stopPreview", [&](const json&) { editor.preview().stop(); });
    ui.commands.add("usualLens",
                    [&](const json&) { editor.navigator().camera().setLens(kUsualLens); });
    ui.feed.watch([&] { return previewMessage(editor); });
    ui.feed.watch(
        [&] {
            Document& document = editor.document();
            return std::tuple(scenes.part().revision(), document.revision(),
                              document.animations().revision());
        },
        [&] { return castMessage(editor); });
}

}  // namespace stageforge
