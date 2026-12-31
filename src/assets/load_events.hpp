#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/clips.hpp"
#include "assets/edited_files.hpp"
#include "assets/model_build.hpp"
#include "assets/paint_base.hpp"
#include "assets/picture_order.hpp"
#include "assets/piece_source.hpp"
#include "assets/room_mesh.hpp"
#include "assets/sky_models.hpp"
#include "assets/sound_build.hpp"
#include "assets/stage_preview.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/stage_light.hpp"
#include "courage/mod/item_looks.hpp"
#include "courage/stage/effects.hpp"
#include "courage/stage/talk.hpp"
#include "project/texture_packs.hpp"
#include "scene/actor_catalogue.hpp"
#include "scene/level.hpp"
#include "scene/place.hpp"
#include "scene/plant_draw.hpp"
#include "stagekit/import/creature.hpp"

namespace stageforge {

struct RegionBlock;

struct StageList {
    std::vector<std::string> names;
    std::string problem;
};
struct PlaceList {
    std::vector<PlaceEntry> places;
};
struct PlaceOpened {
    std::shared_ptr<const OpenPlace> place;
    Scene scene;
};
struct RegionRead {
    std::shared_ptr<const RegionBlock> block;
};
struct PlantsRead {
    std::shared_ptr<const PlantBlock> block;
};
struct PlantsDropped {
    std::uint32_t region = 0;
};
struct ModelMissing {
    std::string model;
};
struct ModelDropped {
    std::string model;
};
struct ErrandDone {
    std::function<void()> finish;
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
    std::vector<std::string> problems;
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
struct PaintOpened {
    std::shared_ptr<const PaintBase> base;
    std::string problem;
};
struct SourceMade {
    GameFile file;
    std::string picture;
    std::string source;
    std::filesystem::path path;
};
struct ModelBrought {
    std::filesystem::path file;
};
struct OwnBlendReady {
    ObjectId object = 0;
    std::string model;
    std::filesystem::path file;
};
struct ModelBuilt {
    std::shared_ptr<const ModelPreview> model;
};
struct CreatureRead {
    std::filesystem::path file;
    std::shared_ptr<const stagekit::Creature> creature;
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
    std::vector<std::string> lost;
};
struct PieceDrawn {};
struct ProbesRead {
    stagekit::ProbeGrid grid;
};
struct StageFinished {};
struct LoadFailed {
    std::string message;
};
struct LoadNote {
    std::string message;
};

using LoadEvent =
    std::variant<StageList, PlaceList, PlaceOpened, RegionRead, PictureRead, PlantsRead,
                 PlantsDropped, ModelMissing, ModelDropped, ErrandDone, ActorList, Scene, RoomData,
                 SkyData, ActorData, StageBuilt, AddedBuilt, ClipList, ClipLoaded, ClipImported,
                 ArrivalList, PiecePicked, PieceMade, PieceDrawn, ModelBuilt, ModelList,
                 ModelOpened, PaintOpened, EditedFile, EditsMade, SourceMade, ModelBrought,
                 OwnBlendReady, CreatureRead, SkyTaken, TalksMade, ArchivesRead, EffectsRead,
                 LooksMade, PackCopied, FileConverted, SoundList, SoundMade, SoundCopied,
                 ProbesRead, StageFinished, LoadFailed, LoadNote>;

}  // namespace stageforge
