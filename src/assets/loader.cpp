#include "assets/loader.hpp"

#include <format>

#include "assets/plant_models.hpp"
#include "assets/stage_file.hpp"
#include "scene/game_stage.hpp"
#include "scene/project_file.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

using stagekit::GameData;
namespace fs = std::filesystem;

Loader::Loader(fs::path disc, const ActorModels& models, std::function<void()> wake)
    : actorModels_(models), queue_(std::move(wake)), hasGame_(!disc.empty()) {
    thread_ = std::thread([this, disc = std::move(disc)] { run(disc); });
}

Loader::~Loader() {
    queue_.stop();
    thread_.join();
}

void Loader::open(const std::string& stage) {
    if (!hasGame_) {
        stagekit::fail("opening {} needs the game disc", stage);
    }
    queue_.cancel();
    requestedStage_ = stage;
    queue_.setStage([this, stage](unsigned request) { loadStage(stage, request); });
}

void Loader::openCustom(const fs::path& folder) {
    queue_.cancel();
    requestedStage_.clear();
    queue_.setStage(
        [this, folder](unsigned request) { loadCustomStage(folder, std::nullopt, request); });
}

void Loader::rebuild(const fs::path& folder, std::vector<Object> models) {
    queue_.setStage([this, folder, models = std::move(models)](unsigned request) {
        loadCustomStage(folder, models, request);
    });
}

void Loader::draftModel(const fs::path& folder, const Object& object) {
    queue_.setDraft([this, folder, object](unsigned request) {
        queue_.send(request, ModelBuilt{cache_.models.load(folder, object)});
    });
}

void Loader::requestModels(const std::vector<Object>& objects) {
    if (!hasGame_) {
        return;
    }
    for (const Object& object : objects) {
        const ActorModel* model = actorModels_.find(object);
        if (model != nullptr && claim(model->key)) {
            queue_.addModel([this, model](unsigned request) { loadModel(*model, request); });
        }
    }
}

void Loader::addGameTask(std::string_view what, LoadQueue::Task task) {
    if (!hasGame_) {
        stagekit::fail("{} need the game disc", what);
    }
    queue_.addQuery([this, task = std::move(task)](unsigned request) {
        if (game_) {
            task(request);
        }
    });
}

void Loader::addClipTask(LoadQueue::Task task) { addGameTask("game animations", std::move(task)); }

void Loader::listClips(const ActorModel& model) {
    addClipTask([this, model](unsigned request) {
        queue_.send(request, ClipList{model.key, findClips(*game_, model, stage_)});
    });
}

void Loader::loadClip(const GameFile& clip) {
    addClipTask([this, clip](unsigned request) {
        queue_.send(request, ClipLoaded{clip, readClip(*game_, clip), false, {}});
    });
}

void Loader::loadSwap(const GameFile& clip, const Swap& swap, const fs::path& folder) {
    addClipTask([this, clip, swap, folder](unsigned request) {
        std::vector<std::string> motions = motionNames(folder / swap.source);
        queue_.send(request, ClipLoaded{clip, readSwap(*game_, clip, swap, stage_, folder), true,
                                        std::move(motions)});
    });
}

void Loader::makeBlend(const ActorModel& model, const GameFile& clip, const fs::path& file,
                       const std::string& source,
                       std::optional<stagekit::JointAnimation> animation) {
    addClipTask(
        [this, model, clip, file, source, animation = std::move(animation)](unsigned request) {
            writeBlend(*game_, model, stage_, clip, animation ? *animation : readClip(*game_, clip),
                       file);
            queue_.send(request, ClipImported{model.key, clip, source, file});
        });
}

void Loader::importClip(const std::string& key, const GameFile& clip, const fs::path& file,
                        const fs::path& folder) {
    addClipTask([this, key, clip, file, folder](unsigned request) {
        queue_.send(request, ClipImported{key, clip, importFile(file, folder), {}});
    });
}

void Loader::listArrivals(const std::string& stage, const fs::path& folder) {
    queue_.addQuery([this, stage, folder](unsigned request) {
        queue_.send(request, ArrivalList{stage, arrivalsIn(readScene(stage, folder))});
    });
}

void Loader::addPieceTask(LoadQueue::Task task) {
    addGameTask("pieces of the game", std::move(task));
}

void Loader::takeSky(const std::string& stage, const fs::path& folder) {
    addGameTask("skies of the game", [this, stage, folder](unsigned request) {
        queue_.send(request, SkyTaken{stageforge::takeSky(*game_, stage, folder)});
    });
}

void Loader::pickPiece(const Ray& ray, std::set<unsigned> rooms, std::shared_ptr<Piece> choice) {
    addPieceTask(
        [this, ray, rooms = std::move(rooms), choice = std::move(choice)](unsigned request) {
            PiecePicked picked = pieces_->pick(stage_, ray, rooms, *choice);
            *choice = picked.piece;
            picked.choice = choice;
            queue_.send(request, std::move(picked));
        });
}

void Loader::makePiece(const Piece& piece, const fs::path& file) {
    addPieceTask([this, piece, file](unsigned request) {
        queue_.send(request, pieces_->make(piece, file));
    });
}

void Loader::drawPiece(const Piece& piece, const fs::path& picture) {
    addPieceTask([this, piece, picture](unsigned) {
        if (!fs::exists(picture)) {
            pieces_->draw(piece, picture);
        }
        queue_.announce(PieceDrawn{});
    });
}

Scene Loader::readScene(const std::string& stage, const fs::path& folder) {
    if (!isCustomStage(folder)) {
        if (!game_) {
            stagekit::fail("reading {} needs the game disc", stage);
        }
        return withChanges(openStage(game_->disc(), stage), folder);
    }
    const std::vector<Object> models = readOwnObjects(folder);
    return withChanges(makeScene(buildStage(folder, models, cache_), models), folder);
}

GameFile Loader::bodyFile(const ActorModel& model) const {
    return stageforge::bodyFile(model, requestedStage_);
}

void Loader::attempt(unsigned request, const std::string& what, const std::function<void()>& load) {
    try {
        load();
    } catch (const std::exception& error) {
        queue_.send(request, LoadFailed{std::format("{}: {}", what, error.what())});
    }
}

void Loader::loadModel(const ActorModel& model, unsigned request) {
    attempt(request, model.archive,
            [&] { queue_.send(request, loadActor(*game_, stage_, model)); });
}

void Loader::loadActors(const Scene& scene, unsigned request) {
    try {
        for (const Plant plant : kPlants) {
            queue_.send(request, loadPlant(*game_, plant));
        }
    } catch (const std::exception& error) {
        queue_.send(request, LoadFailed{error.what()});
    }
    for (const auto& [id, object] : scene.objects()) {
        const ActorModel* model = actorModels_.find(object);
        if (model != nullptr && queue_.claim(model->key, request)) {
            loadModel(*model, request);
        }
    }
}

void Loader::loadStage(const std::string& stage, unsigned request) {
    stage_ = stage;
    const Scene scene = openStage(game_->disc(), stage);
    auto offsets = roomOffsets(scene);
    queue_.send(request, scene);
    attempt(request, "Sky", [&] {
        if (auto sky = loadSky(*game_, stage)) {
            queue_.send(request, std::move(*sky));
        }
    });
    for (const LayoutFile& file : scene.files()) {
        if (request != queue_.request()) {
            return;
        }
        if (!file.room) {
            continue;
        }
        const unsigned room = *file.room;
        attempt(request, std::format("Room {}", room),
                [&] { queue_.send(request, loadRoom(*game_, stage, room, offsets[room])); });
    }
    loadActors(scene, request);
    queue_.send(request, StageFinished{});
}

void Loader::loadCustomStage(const fs::path& folder,
                             const std::optional<std::vector<Object>>& models, unsigned request) {
    const std::vector<Object> objects = models ? *models : readOwnObjects(folder);
    const auto stage = std::make_shared<const CustomStage>(buildStage(folder, objects, cache_));
    std::optional<Scene> scene;
    if (!models) {
        scene = makeScene(*stage, objects);
    }
    stage_.clear();
    queue_.send(request, StageBuilt{stage, scene});
    for (const std::string& problem : stage->problems) {
        queue_.send(request, LoadFailed{problem});
    }
    if (scene && game_) {
        loadActors(*scene, request);
    }
    queue_.send(request, StageFinished{});
}

void Loader::listActors() {
    try {
        auto actors =
            actorCatalogue(game_->disc(), [this] { return queue_.stopping() || queue_.hasTask(); });
        if (!actors) {
            return;
        }
        queue_.announce(ActorList{std::move(*actors)});
    } catch (const std::exception& error) {
        queue_.announce(LoadFailed{error.what()});
    }
    actorsListed_ = true;
}

void Loader::openDisc(const fs::path& disc) {
    if (hasGame_) {
        try {
            game_ = std::make_unique<GameData>(disc);
            pieces_ = std::make_unique<PieceSource>(*game_);
            queue_.announce(StageList{stageNames(game_->disc())});
            return;
        } catch (const std::exception& error) {
            hasGame_ = false;
            pieces_.reset();
            game_.reset();
            queue_.announce(LoadFailed{error.what()});
        }
    }
    queue_.announce(StageList{});
    queue_.announce(ActorList{knownActors()});
    actorsListed_ = true;
}

void Loader::run(const fs::path& disc) {
    openDisc(disc);
    while (!queue_.stopping()) {
        if (const auto job = queue_.next(actorsListed_)) {
            try {
                job->task(job->request);
            } catch (const std::exception& error) {
                queue_.send(job->request, LoadFailed{error.what()});
                queue_.send(job->request, StageFinished{});
            }
            queue_.finish();
        } else if (!actorsListed_) {
            listActors();
        }
    }
}

}  // namespace stageforge
