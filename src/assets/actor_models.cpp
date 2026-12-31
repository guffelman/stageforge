#include "assets/actor_models.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>

#include "assets/model_build.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
using stagekit::Vec3;

ActorModel::Field readField(const std::string& name) {
    if (name == "angleX") {
        return ActorModel::Field::AngleX;
    }
    if (name == "angleZ") {
        return ActorModel::Field::AngleZ;
    }
    return ActorModel::Field::Params;
}

ActorModel::Condition readCondition(const json& in) {
    return {readField(in.value("field", "params")), in.at("mask").get<std::uint32_t>(),
            in.at("shift").get<unsigned>(), in.at("equals").get<std::uint32_t>()};
}

ActorModel readModel(const json& in) {
    ActorModel out;
    if (!in.at("when").is_null()) {
        out.when = readCondition(in.at("when"));
    }
    out.archive = in.at("archive").get<std::string>();
    out.scale = in.value("scale", 1.0F);
    out.usesScale = in.value("sized", false);
    out.key = out.archive;
    for (const json& model : in.at("models")) {
        ActorPart& part = out.parts.emplace_back();
        if (model.is_string()) {
            part.file = model.get<std::string>();
        } else {
            part.file = model.at("file").get<std::string>();
            part.joint = model.value("joint", "");
        }
        out.key += "/" + part.file;
    }
    if (const auto found = in.find("animation"); found != in.end() && found->is_string()) {
        out.animation = found->get<std::string>();
        out.key += ":" + out.animation;
    }
    out.key += std::format("*{}", out.scale);
    return out;
}

std::vector<stagekit::Matrix> inverseRest(const stagekit::Skeleton& skeleton) {
    std::vector<stagekit::Matrix> out =
        skeleton.drawMatrices(skeleton.jointMatrices(skeleton.rest()));
    for (stagekit::Matrix& matrix : out) {
        matrix = matrix.inverse();
    }
    return out;
}

std::vector<stagekit::Matrix> skin(const ActorBody& body,
                                   std::span<const stagekit::Matrix> joints) {
    if (body.skeleton.drawList.empty()) {
        return {stagekit::Matrix{}};
    }
    std::vector<stagekit::Matrix> out = body.skeleton.drawMatrices(joints);
    for (std::size_t index = 0; index < out.size(); ++index) {
        out[index] = out[index] * body.inverseRest[index];
    }
    return out;
}

ActorBody bodyOf(const stagekit::Model& model) {
    ActorBody out;
    out.mesh.add(model, {}, kActorAmbient);
    out.skeleton = model.skeleton;
    out.inverseRest = inverseRest(out.skeleton);
    return out;
}

ActorBody readBody(stagekit::GameData& game, const GameFile& source, const std::string& stage) {
    return bodyOf(game.model(source.archive, nameOf(source), stage));
}

}  // namespace

GameFile resolveFile(const std::string& name, const std::string& archive,
                     const std::string& stage) {
    std::string holder = archive;
    std::string file = name;
    if (const std::size_t split = name.find('/'); split != std::string::npos) {
        holder = name.substr(0, split);
        file = name.substr(split + 1);
    }
    const std::string folder = holder == "STG_00" ? "/res/Stage/" + stage + "/" : "/res/Object/";
    return {folder + holder + ".arc", file};
}

bool ActorModel::matches(const Object& object) const {
    if (!when) {
        return true;
    }
    std::uint32_t value = 0;
    switch (when->field) {
        case Field::Params: value = object.params; break;
        case Field::AngleX: value = static_cast<std::uint16_t>(object.angle[0]); break;
        case Field::AngleZ: value = static_cast<std::uint16_t>(object.angle[2]); break;
    }
    return (value & when->mask) >> when->shift == when->equals;
}

ActorModels ActorModels::read(const std::filesystem::path& file) {
    ActorModels out;
    const json table = stagekit::parseJson(stagekit::readText(file));
    for (const auto& [name, models] : table.items()) {
        std::vector<ActorModel>& list = out.models_[name];
        for (const json& model : models) {
            list.push_back(readModel(model));
        }
    }
    return out;
}

const ActorModel* ActorModels::find(const Object& object) const {
    const auto found = models_.find(object.name);
    if (found == models_.end()) {
        return nullptr;
    }
    for (const ActorModel& model : found->second) {
        if (model.matches(object)) {
            return model.parts.empty() ? nullptr : &model;
        }
    }
    return nullptr;
}

const ActorModel* ActorModels::byKey(const std::string& key) const {
    for (const auto& [name, models] : models_) {
        const auto found = std::ranges::find(models, key, &ActorModel::key);
        if (found != models.end()) {
            return &*found;
        }
    }
    return nullptr;
}

std::vector<GameFile> ActorModels::files(const Object& object, const std::string& stage) const {
    std::vector<GameFile> out;
    if (const ActorModel* actor = find(object)) {
        for (const ActorPart& part : actor->parts) {
            out.push_back(resolveFile(part.file, actor->archive, stage));
        }
    }
    return out;
}

bool ActorModels::hidden(const Object& object) const {
    const auto found = models_.find(object.name);
    return found != models_.end() && find(object) == nullptr;
}

std::vector<std::vector<stagekit::Matrix>> ActorData::skinMatrices(float seconds,
                                                                   const Wind& wind) const {
    if (plant) {
        return {swayPoses(*plant, seconds, wind)};
    }
    return skinMatrices(joints(seconds));
}

std::vector<stagekit::Matrix> ActorData::joints(float seconds) const {
    const stagekit::Skeleton& skeleton = bodies.front().skeleton;
    return skeleton.jointMatrices(
        animation ? animation->pose(skeleton, animation->playback.frameAt(seconds))
                  : skeleton.rest());
}

std::vector<std::vector<Vec3>> ActorData::jointPoints(float seconds) const {
    return jointPoints(joints(seconds));
}

std::vector<std::vector<Vec3>> ActorData::jointPoints(
    std::span<const stagekit::Matrix> joints) const {
    std::vector<std::vector<Vec3>> out;
    for (const ActorBody& body : bodies) {
        const bool isFirst = out.empty();
        std::vector<Vec3>& points = out.emplace_back();
        const auto rest = isFirst ? std::vector(joints.begin(), joints.end())
                                  : body.skeleton.jointMatrices(body.skeleton.rest());
        for (const stagekit::Matrix& joint : rest) {
            const Vec3 point = joint.point({});
            points.push_back(body.attachedTo ? joints[*body.attachedTo].point(point) : point);
        }
    }
    return out;
}

std::vector<std::vector<stagekit::Matrix>> ActorData::skinMatrices(
    std::span<const stagekit::Matrix> joints) const {
    std::vector<std::vector<stagekit::Matrix>> out;
    out.push_back(skin(bodies.front(), joints));
    for (std::size_t index = 1; index < bodies.size(); ++index) {
        const ActorBody& body = bodies[index];
        out.push_back(skin(body, body.skeleton.jointMatrices(body.skeleton.rest())));
        if (!body.attachedTo) {
            continue;
        }
        for (stagekit::Matrix& bone : out.back()) {
            bone = joints[*body.attachedTo] * bone;
        }
    }
    return out;
}

ActorData actorOf(const std::string& key, const stagekit::Model& model) {
    ActorData out;
    out.key = key;
    out.bodies.push_back(bodyOf(model));
    out.bounds = out.bodies.front().mesh.bounds;
    return out;
}

ActorData loadAsset(stagekit::GameData& game, const GameFile& file) {
    return actorOf(kAssetKey, game.model(file.archive, nameOf(file), ""));
}

std::string creatureKey(const std::filesystem::path& file) {
    return "creature:" + file.generic_string();
}

ActorData loadCreature(const std::string& key, const stagekit::Creature& creature) {
    return actorOf(key, creature.model);
}

ActorData loadActor(stagekit::GameData& game, const std::string& stage, const ActorModel& actor) {
    ActorData out;
    out.key = actor.key;
    out.scale = actor.scale;
    for (const ActorPart& part : actor.parts) {
        ActorBody body = readBody(game, resolveFile(part.file, actor.archive, stage), stage);
        if (!part.joint.empty() && !out.bodies.empty()) {
            body.attachedTo = out.bodies.front().skeleton.find(part.joint);
        }
        if (!body.attachedTo && !body.mesh.vertices.empty()) {
            out.bounds.add(body.mesh.bounds.low);
            out.bounds.add(body.mesh.bounds.high);
        }
        out.bodies.push_back(std::move(body));
    }
    if (actor.animation.empty()) {
        return out;
    }
    const GameFile source = resolveFile(actor.animation, actor.archive, stage);
    const stagekit::Archive& archive = game.archive(source.archive);
    auto animation = stagekit::JointAnimation::read(archive.get(source.file));
    if (animation.joints.size() >= out.bodies.front().skeleton.joints.size()) {
        out.animation = std::move(animation);
        out.clip = withFolder(game, source);
    }
    return out;
}

}  // namespace stageforge
