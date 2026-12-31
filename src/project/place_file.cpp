#include "project/place_file.hpp"

#include <algorithm>
#include <iterator>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_numbers.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json toJson(const stagekit::Vec3& value) { return {value.x, value.y, value.z}; }

stagekit::PlacedObject readObject(const json& in) {
    stagekit::PlacedObject out{.id = in.value("id", std::string()),
                               .whole = in.value("whole", std::string()),
                               .model = in.at("model").get<std::string>(),
                               .variation = in.value("variation", std::string()),
                               .region = in.value("region", std::string()),
                               .parent = in.value("parent", std::string()),
                               .position = stagekit::readVec3(in.at("position")),
                               .scale = stagekit::readVec3(in.at("scale")),
                               .nearest = stagekit::checkedNumber<float>(in.at("nearest")),
                               .farthest = stagekit::checkedNumber<float>(in.at("farthest"))};
    for (std::size_t part = 0; part < out.turn.size(); ++part) {
        out.turn[part] = stagekit::checkedNumber<float>(in.at("turn").at(part));
    }
    for (const json& fact : in.at("facts")) {
        out.facts.emplace_back(fact.at(0).get<std::string>(), fact.at(1).get<std::string>());
    }
    return out;
}

std::vector<stagekit::PlacedObject> readObjects(const json& in, const char* name) {
    std::vector<stagekit::PlacedObject> out;
    if (const auto found = in.find(name); found != in.end()) {
        std::ranges::transform(*found, std::back_inserter(out), readObject);
    }
    return out;
}

json toJson(const stagekit::PlacedObject& object) {
    json facts = json::array();
    for (const auto& [name, value] : object.facts) {
        facts.push_back({name, value});
    }
    json out{{"id", object.id},           {"whole", object.whole},
             {"model", object.model},     {"position", toJson(object.position)},
             {"turn", object.turn},       {"scale", toJson(object.scale)},
             {"nearest", object.nearest}, {"farthest", object.farthest},
             {"facts", std::move(facts)}};
    if (!object.variation.empty()) {
        out["variation"] = object.variation;
    }
    if (!object.region.empty()) {
        out["region"] = object.region;
    }
    if (!object.parent.empty()) {
        out["parent"] = object.parent;
    }
    return out;
}

json toJson(const std::vector<stagekit::PlacedObject>& objects) {
    json out = json::array();
    for (const stagekit::PlacedObject& object : objects) {
        out.push_back(toJson(object));
    }
    return out;
}

}  // namespace

SavedPlace readPlaceFile(const std::filesystem::path& file) {
    try {
        const json in = json::parse(stagekit::readText(file));
        return {{.added = readObjects(in, "added"),
                 .changed = readObjects(in, "changed"),
                 .removed = readObjects(in, "removed")},
                readObjects(in, "originals")};
    } catch (const json::exception& error) {
        stagekit::fail("{} could not be read: {}", file.string(), error.what());
    }
}

void writePlaceFile(const std::filesystem::path& file, const stagekit::PlaceEdits& edits,
                    const std::vector<stagekit::PlacedObject>& originals) {
    json out{{"added", toJson(edits.added)},
             {"changed", toJson(edits.changed)},
             {"removed", toJson(edits.removed)}};
    if (!originals.empty()) {
        out["originals"] = toJson(originals);
    }
    std::filesystem::create_directories(file.parent_path());
    stagekit::replaceText(file, out.dump(2) + '\n');
}

}  // namespace stageforge
