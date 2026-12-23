#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/clips.hpp"
#include "assets/custom_stage.hpp"
#include "assets/piece_source.hpp"
#include "assets/room_mesh.hpp"
#include "assets/sky_models.hpp"
#include "scene/actor_catalogue.hpp"
#include "scene/exits.hpp"
#include "scene/scene.hpp"

namespace stageforge {

struct StageList {
    std::vector<std::string> names;
};
struct ActorList {
    std::vector<ActorEntry> actors;
};
struct StageBuilt {
    std::shared_ptr<const CustomStage> stage;
    std::optional<Scene> scene;
};
struct ClipList {
    std::string key;
    std::vector<ClipInfo> clips;
};
struct ClipLoaded {
    GameFile clip;
    stagekit::JointAnimation animation;
    bool swapped = false;
    std::vector<std::string> motions;
};
struct ClipImported {
    std::string key;
    GameFile clip;
    std::string source;
    std::filesystem::path blend;
};
struct ArrivalList {
    std::string stage;
    std::vector<Arrival> arrivals;
};
struct ModelBuilt {
    std::shared_ptr<const CustomModel> model;
};
struct SkyTaken {
    StageLight light;
};
struct PieceDrawn {};
struct StageFinished {};
struct LoadFailed {
    std::string message;
};

using LoadEvent =
    std::variant<StageList, ActorList, Scene, RoomData, SkyData, ActorData, StageBuilt, ClipList,
                 ClipLoaded, ClipImported, ArrivalList, PiecePicked, PieceMade, PieceDrawn,
                 ModelBuilt, SkyTaken, StageFinished, LoadFailed>;

}  // namespace stageforge
