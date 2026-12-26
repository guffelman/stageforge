#include "editor/cutscene_editor.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "stagekit/formats/archive.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kNewSeconds = 3;

std::string archivePath(const stagekit::StageMod& stage) {
    if (stage.isNew) {
        return "res/Stage/" + stage.stage + "/Stg_00.arc";
    }
    return stagekit::stageArchive(stage.stage).substr(1);
}

stagekit::Bytes takeArchive(stagekit::StageMod& stage, const std::string& path,
                            const stagekit::Bytes* original) {
    if (const auto whole = stage.overrides.extract(path)) {
        return std::move(whole.mapped());
    }
    if (original == nullptr) {
        stagekit::fail("save {} once more, its cutscenes need the files of the stage", stage.stage);
    }
    auto archive = stagekit::Archive::read(*original);
    const std::string inside = path + "/";
    std::erase_if(stage.overrides, [&](auto& entry) {
        if (!entry.first.starts_with(inside)) {
            return false;
        }
        archive.replace(entry.first.substr(inside.size()), std::move(entry.second));
        return true;
    });
    return archive.write();
}

stagekit::Vec3 rounded(const stagekit::Vec3& point) {
    return {std::round(point.x), std::round(point.y), std::round(point.z)};
}

json toJson(const stagekit::Vec3& point) {
    const auto [x, y, z] = rounded(point);
    return {x, y, z};
}

json toJson(const stagekit::CameraView& view) {
    return {{"eye", toJson(view.eye)}, {"target", toJson(view.target)}, {"fov", view.fov}};
}

json newShot(const stagekit::CameraView& view) {
    return {{"from", toJson(view)}, {"seconds", kNewSeconds}, {"text", ""}};
}

template <typename Held>
auto& sceneIn(Held& held, unsigned number) {
    const auto found =
        std::ranges::find_if(held, [&](const json& scene) { return scene.at("number") == number; });
    if (found == held.end()) {
        stagekit::fail("there is no cutscene {}", number);
    }
    return *found;
}

json& shotIn(json& held, const ShotId& id) {
    return sceneIn(held, id.number).at("shots").at(id.shot);
}

}  // namespace

stagekit::Vec3 castHome(const Object& object) { return rounded(object.asSaved().position); }

const ProjectPart& cutscenesPart() {
    static const ProjectPart cutscenes{
        "cutscenes", json::array(),
        [](const json& held) { (void)stagekit::readCutscenes(held.dump()); },
        [](const json& held) { return held.empty(); }};
    return cutscenes;
}

void CutsceneEditor::add(const std::string& name, unsigned number, const std::string& stage,
                         const stagekit::CameraView& view) {
    json held = part_.held();
    held.push_back({{"name", name},
                    {"stage", stage},
                    {"number", number},
                    {"shots", json::array({newShot(view)})}});
    part_.edit(std::move(held));
}

void CutsceneEditor::addShot(unsigned number, const stagekit::CameraView& view) {
    json held = part_.held();
    sceneIn(held, number).at("shots").push_back(newShot(view));
    part_.edit(std::move(held));
}

void CutsceneEditor::setView(const ShotEnd& end, const stagekit::CameraView& view) {
    json held = part_.held();
    shotIn(held, end.id)[end.last ? "to" : "from"] = toJson(view);
    part_.edit(std::move(held));
}

void CutsceneEditor::addToCast(const ShotId& shot, const Object& object) {
    if (!object.isActor()) {
        stagekit::fail("only characters and things of the game can act");
    }
    json held = part_.held();
    json& cast = shotIn(held, shot)["cast"];
    const json home = toJson(castHome(object));
    if (std::ranges::any_of(cast, [&](const json& part) {
            return part.at("actor") == object.name && part.at("home") == home;
        })) {
        stagekit::fail("this one already acts in the shot");
    }
    cast.push_back({{"actor", object.name}, {"home", home}, {"move", "stand"}});
    part_.edit(std::move(held));
}

void CutsceneEditor::setSpot(const ShotId& shot, std::optional<std::size_t> part,
                             const std::string& move, const stagekit::Vec3& position, float yaw) {
    json held = part_.held();
    json& in = shotIn(held, shot);
    json& act = part ? in.at("cast").at(*part) : in["link"];
    act["move"] = move;
    act["position"] = toJson(position);
    act["yaw"] = std::round(yaw);
    part_.edit(std::move(held));
}

bool CutsceneEditor::moveHomes(const std::string& stage, const std::vector<HomeMove>& moves) {
    json held = part_.held();
    const auto follow = [&](json& part) {
        const auto move = std::ranges::find_if(moves, [&](const HomeMove& one) {
            return part.at("actor") == one.actor && part.at("home") == toJson(one.from);
        });
        if (move != moves.end()) {
            part["home"] = toJson(move->to);
        }
    };
    for (json& scene : held) {
        if (scene.at("stage") != stage) {
            continue;
        }
        for (json& shot : scene.at("shots")) {
            if (const auto cast = shot.find("cast"); cast != shot.end()) {
                std::ranges::for_each(*cast, follow);
            }
        }
    }
    if (held == part_.held()) {
        return false;
    }
    part_.edit(std::move(held));
    return true;
}

stagekit::Cutscene CutsceneEditor::scene(unsigned number) const {
    const json one = json::array({sceneIn(part_.held(), number)});
    return stagekit::readCutscenes(one.dump()).front();
}

std::vector<stagekit::Cutscene> CutsceneEditor::scenes() const {
    return stagekit::readCutscenes(part_.held().dump());
}

std::vector<stagekit::SpokenLine> CutsceneEditor::lines() const {
    return stagekit::spokenLines(scenes());
}

void CutsceneEditor::watch(const std::vector<std::string>& gameStages) {
    std::vector<std::string> wanted;
    std::ranges::copy_if(gameStages, std::back_inserter(wanted), [&](const std::string& stage) {
        return std::ranges::any_of(part_.held(),
                                   [&](const json& scene) { return scene.at("stage") == stage; });
    });
    if (wanted == asked_ || !loader_.hasGame()) {
        return;
    }
    asked_ = std::move(wanted);
    archives_.clear();
    loader_.askForProject("stages with cutscenes", [stages = asked_](const GameWork& work) {
        ArchivesRead read;
        for (const std::string& stage : stages) {
            read.archives[stage] = work.game.archive(stagekit::stageArchive(stage)).write();
        }
        work.announce(std::move(read));
    });
}

void CutsceneEditor::show(ArchivesRead& read) { archives_ = std::move(read.archives); }

void CutsceneEditor::requireBuilt() const {
    if (!ready()) {
        loader_.failUnbuilt("cutscenes");
    }
}

void CutsceneEditor::addTo(stagekit::Mod& mod) const {
    std::vector<stagekit::Cutscene> all = scenes();
    mod.cast = stagekit::castFile(all);
    mod.cues = stagekit::cueNames(all);
    std::map<std::string, std::vector<stagekit::Cutscene>> byStage;
    for (stagekit::Cutscene& scene : all) {
        byStage[scene.stage].push_back(std::move(scene));
    }
    for (stagekit::StageMod& stage : mod.stages) {
        const auto found = byStage.find(stage.stage);
        if (found == byStage.end()) {
            continue;
        }
        const auto original = archives_.find(stage.stage);
        const std::string path = archivePath(stage);
        stage.overrides[path] = stagekit::withCutscenes(
            takeArchive(stage, path, original == archives_.end() ? nullptr : &original->second),
            found->second);
    }
}

}  // namespace stageforge
