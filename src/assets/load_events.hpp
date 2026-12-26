#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/clips.hpp"
#include "assets/edited_files.hpp"
#include "assets/model_build.hpp"
#include "assets/piece_source.hpp"
#include "assets/room_mesh.hpp"
#include "assets/sky_models.hpp"
#include "assets/sound_build.hpp"
#include "assets/stage_preview.hpp"
#include "scene/actor_catalogue.hpp"
#include "scene/level.hpp"
#include "scene/texture_packs.hpp"
#include "stagekit/framework/item_looks.hpp"
#include "stagekit/level/exits.hpp"
#include "stagekit/level/stage_light.hpp"
#include "stagekit/stage/effects.hpp"
#include "stagekit/stage/talk.hpp"

namespace stageforge {

struct StageList {
    std::vector<std::string> names;
};
struct SoundList {
    std::vector<std::string> names;
};
struct ActorList {
    std::vector<ActorEntry> actors;
};
struct StageBuilt {
    std::shared_ptr<const level::CustomStage> stage;
    std::shared_ptr<const StagePreview> preview;
    std::optional<Scene> scene;
};
struct AddedBuilt {
    std::shared_ptr<const AddedPreview> added;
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
    std::vector<level::Arrival> arrivals;
};
struct ModelList {
    std::vector<GameFile> files;
};
struct ModelOpened {
    ModelDetails details;
};
struct SourceMade {
    GameFile file;
    std::string picture;
    std::string source;
    std::filesystem::path path;
};
struct OwnBlendReady {
    ObjectId object = 0;
    std::string model;
    std::filesystem::path file;
};
struct ModelBuilt {
    std::shared_ptr<const ModelPreview> model;
};
struct SkyTaken {
    StageLight light;
};
struct TalksMade {
    unsigned request = 0;
    stagekit::TalkFiles files;
};
struct ArchivesRead {
    std::map<std::string, stagekit::Bytes> archives;
};
struct EffectsRead {
    std::shared_ptr<const stagekit::ParticleFiles> files;
};
struct LooksMade {
    unsigned request = 0;
    stagekit::ItemLooks looks;
    std::string problem;
};
struct PackCopied {
    std::filesystem::path project;
    PackEntry pack;
};
struct FileConverted {
    std::filesystem::path file;
};
struct PieceDrawn {};
struct ProbesRead {
    stagekit::ProbeGrid grid;
};
struct StageFinished {};
struct LoadFailed {
    std::string message;
};

using LoadEvent =
    std::variant<StageList, ActorList, Scene, RoomData, SkyData, ActorData, StageBuilt, AddedBuilt,
                 ClipList, ClipLoaded, ClipImported, ArrivalList, PiecePicked, PieceMade,
                 PieceDrawn, ModelBuilt, ModelList, ModelOpened, EditedFile, SourceMade,
                 OwnBlendReady, SkyTaken, TalksMade, ArchivesRead, EffectsRead, LooksMade,
                 PackCopied, FileConverted, SoundList, SoundMade, SoundCopied, ProbesRead,
                 StageFinished, LoadFailed>;

}  // namespace stageforge
