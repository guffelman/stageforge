#include "scene/stage_edits.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>
#include <tuple>

#include "scene/exit_json.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/json_numbers.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr int kVersion = 2;

json toJson(const Object& object, const Scene& scene) {
    json out{{"file", scene.files()[object.file].archive},
             {"list", object.tag},
             {"name", object.name},
             {"params", std::format("{:08X}", object.params)},
             {"position", {object.position.x, object.position.y, object.position.z}},
             {"angle", object.angle},
             {"setId", object.setId}};
    if (hasScale(object.tag)) {
        out["scale"] = {object.scale.x, object.scale.y, object.scale.z};
    }
    if (!object.script.empty()) {
        out["script"] = object.script;
    }
    if (object.exit) {
        out["exit"] = exitToJson(*object.exit);
    }
    if (object.slot) {
        out["slot"] = *object.slot;
    }
    return out;
}

Object readObject(const json& in, const Scene& scene) {
    Object out;
    const auto archive = in.at("file").get<std::string>();
    const auto file = std::ranges::find(scene.files(), archive, &LayoutFile::archive);
    out.tag = in.at("list").get<std::string>();
    if (file == scene.files().end() || recordSize(out.tag) == 0) {
        stagekit::fail("the project names {} in {}, which this stage does not have", out.tag,
                       archive);
    }
    out.file = static_cast<std::size_t>(file - scene.files().begin());
    out.name = in.at("name").get<std::string>();
    out.params = readParams(in.at("params"));
    out.position = readVec3(in.at("position"));
    out.angle = readAngle(in.at("angle"));
    out.setId = checkedNumber<std::uint16_t>(in.at("setId"));
    if (in.contains("scale")) {
        out.scale = readVec3(in.at("scale"));
    }
    out.script = in.value("script", "");
    if (in.contains("slot")) {
        out.slot = checkedNumber<std::uint32_t>(in.at("slot"));
    }
    if (in.contains("exit")) {
        out.exit = readExit(in.at("exit"));
    } else {
        readDestination(out, scene);
    }
    return out;
}

const Object& findOriginal(const Scene& scene, const Object& object) {
    for (const auto& [id, original] : scene.objects()) {
        if (original.file == object.file && original.tag == object.tag &&
            original.slot == object.slot) {
            return original;
        }
    }
    stagekit::fail("the project changes {} in {}, which this stage does not have", object.name,
                   object.tag);
}

json toJson(const Swaps& swaps) {
    json out = json::array();
    for (const auto& [clip, swap] : swaps) {
        json& item = out.emplace_back(json{{"archive", clip.archive},
                                           {"file", clip.file},
                                           {"modelArchive", swap.model.archive},
                                           {"model", swap.model.file},
                                           {"source", swap.source}});
        if (!swap.motion.empty()) {
            item["motion"] = swap.motion;
        }
    }
    return out;
}

Swaps readSwaps(const json& in) {
    Swaps out;
    for (const json& item : in) {
        const auto text = [&](const char* key) { return item.at(key).get<std::string>(); };
        Swap& swap = out[{text("archive"), text("file")}];
        swap.model = {text("modelArchive"), text("model")};
        swap.source = localPath(text("source"));
        swap.motion = item.value("motion", "");
    }
    return out;
}

json readChanges(const std::filesystem::path& file) {
    json out = json::parse(stagekit::readText(file));
    if (out.at("version") != kVersion) {
        stagekit::fail("{} was saved by another version of stageforge", file.string());
    }
    return out;
}

}  // namespace

void writeStageEdits(const Scene& original, const Scene& scene, const Swaps& swaps,
                     const std::filesystem::path& file) {
    json changed = json::array();
    json added = json::array();
    json removed = json::array();
    for (const auto& [id, object] : scene.objects()) {
        if (object.isOwn()) {
            continue;
        }
        const Object* before = original.find(id);
        if (before == nullptr) {
            added.push_back(toJson(object, scene));
        } else if (*before != object) {
            changed.push_back(toJson(object, scene));
        }
    }
    for (const auto& [id, object] : original.objects()) {
        if (!object.isOwn() && scene.find(id) == nullptr) {
            removed.push_back(toJson(object, original));
        }
    }
    const json out{{"version", kVersion}, {"stage", scene.stage()}, {"changed", changed},
                   {"added", added},      {"removed", removed},     {"animations", toJson(swaps)}};
    stagekit::replaceText(file, out.dump(2) + "\n");
}

StageEdits readStageEdits(Scene& scene, const std::filesystem::path& file) {
    const json in = readChanges(file);
    StageEdits edits;
    edits.swaps = readSwaps(in.at("animations"));
    Change& out = edits.change;
    for (const json& item : in.at("changed")) {
        Object object = readObject(item, scene);
        const Object& before = findOriginal(scene, object);
        object.id = before.id;
        object.path = before.path;
        out.before.push_back(before);
        out.after.push_back(std::move(object));
    }
    for (const json& item : in.at("removed")) {
        out.before.push_back(findOriginal(scene, readObject(item, scene)));
    }
    for (const json& item : in.at("added")) {
        Object object = readObject(item, scene);
        if (object.isExitRow()) {
            stagekit::fail("the project adds an exit with no box or door");
        }
        if (object.isPathPoint()) {
            stagekit::fail("the project adds a path point, which is not possible yet");
        }
        object.id = scene.nextId();
        object.slot.reset();
        out.after.push_back(std::move(object));
    }
    return edits;
}

std::vector<stagekit::ScriptPlace> readScriptPlaces(const std::filesystem::path& file) {
    const json in = readChanges(file);
    std::vector<stagekit::ScriptPlace> out;
    for (const char* list : {"changed", "added"}) {
        for (const json& item : in.at(list)) {
            if (item.contains("script")) {
                out.push_back(
                    {item.at("script").get<std::string>(), readVec3(item.at("position"))});
            }
        }
    }
    sortPlaces(out);
    return out;
}

Scene withChanges(Scene scene, const std::filesystem::path& folder) {
    if (std::filesystem::exists(folder / kStageEditsFile)) {
        const StageEdits edits = readStageEdits(scene, folder / kStageEditsFile);
        scene.replace(edits.change.before, edits.change.after);
    }
    return scene;
}

std::map<std::string, stagekit::Bytes> exportLayouts(const Scene& scene) {
    std::map<std::string, stagekit::Bytes> out;
    for (std::size_t index = 0; index < scene.files().size(); ++index) {
        const LayoutFile& file = scene.files()[index];
        stagekit::Bytes data = patchLayout(scene, index);
        if (data != file.original) {
            out[file.archive.substr(1) + "/" + file.member] = std::move(data);
        }
    }
    return out;
}

}  // namespace stageforge
