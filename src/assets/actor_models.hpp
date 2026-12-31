#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "assets/room_mesh.hpp"
#include "assets/solid_shape.hpp"
#include "courage/level/swaps.hpp"
#include "scene/level.hpp"
#include "scene/plants.hpp"
#include "stagekit/import/creature.hpp"

namespace stageforge {

struct ActorPart {
    std::string file;
    std::string joint;
    bool operator==(const ActorPart&) const = default;
};

struct ActorModel {
    enum class Field { Params, AngleX, AngleZ };

    struct Condition {
        Field field = Field::Params;
        std::uint32_t mask = 0;
        unsigned shift = 0;
        std::uint32_t equals = 0;
    };

    std::optional<Condition> when;
    std::string archive;
    std::vector<ActorPart> parts;
    std::string animation;
    float scale = 1;
    bool usesScale = false;
    std::string key;

    [[nodiscard]] bool matches(const Object& object) const;
};

class ActorModels {
public:
    ActorModels() = default;
    [[nodiscard]] static ActorModels read(const std::filesystem::path& file);

    [[nodiscard]] const ActorModel* find(const Object& object) const;
    [[nodiscard]] const ActorModel* byKey(const std::string& key) const;
    [[nodiscard]] bool hidden(const Object& object) const;
    [[nodiscard]] std::vector<GameFile> files(const Object& object, const std::string& stage) const;

private:
    std::map<std::string, std::vector<ActorModel>, std::less<>> models_;
};

struct ActorBody {
    MeshData mesh;
    stagekit::Skeleton skeleton;
    std::vector<stagekit::Matrix> inverseRest;
    std::optional<std::size_t> attachedTo;
};

struct ActorData {
    std::string key;
    float scale = 1;
    std::vector<ActorBody> bodies;
    std::optional<stagekit::JointAnimation> animation;
    GameFile clip;
    std::optional<Plant> plant;
    stagekit::Bounds bounds;
    std::shared_ptr<const SolidShape> shape;
    std::size_t firstStep = 0;

    [[nodiscard]] std::vector<std::vector<stagekit::Matrix>> skinMatrices(
        float seconds, const Wind& wind = {}) const;
    [[nodiscard]] std::vector<std::vector<stagekit::Matrix>> skinMatrices(
        std::span<const stagekit::Matrix> joints) const;
    [[nodiscard]] std::vector<std::vector<stagekit::Vec3>> jointPoints(float seconds) const;
    [[nodiscard]] std::vector<std::vector<stagekit::Vec3>> jointPoints(
        std::span<const stagekit::Matrix> joints) const;
    [[nodiscard]] bool fits(std::span<const stagekit::Matrix> joints) const {
        return !joints.empty() && !bodies.empty() &&
               joints.size() == bodies.front().skeleton.joints.size();
    }
    [[nodiscard]] bool animated() const { return animation || plant; }

private:
    [[nodiscard]] std::vector<stagekit::Matrix> joints(float seconds) const;
};

[[nodiscard]] GameFile resolveFile(const std::string& name, const std::string& archive,
                                   const std::string& stage);
inline constexpr const char* kAssetKey = "asset";

[[nodiscard]] ActorData actorOf(const std::string& key, const stagekit::Model& model);
[[nodiscard]] ActorData loadAsset(stagekit::GameData& game, const GameFile& file);
[[nodiscard]] std::string creatureKey(const std::filesystem::path& file);
[[nodiscard]] ActorData loadCreature(const std::string& key, const stagekit::Creature& creature);
[[nodiscard]] ActorData loadActor(stagekit::GameData& game, const std::string& stage,
                                  const ActorModel& model);

}  // namespace stageforge
