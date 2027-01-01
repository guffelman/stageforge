#include "assets/loader.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <ranges>

#include "assets/asset_copy.hpp"
#include "assets/model_list.hpp"
#include "assets/plant_models.hpp"
#include "courage/level/game_stage.hpp"
#include "courage/level/stage_edits.hpp"
#include "courage/level/stage_file.hpp"
#include "scene/level.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

using stagekit::GameData;
namespace fs = std::filesystem;
namespace {

constexpr std::string_view kNoDisc = "it is not a GameCube disc image";
constexpr std::string_view kRightDisc = "Choose an .iso or .rvz of Twilight Princess";

}  // namespace

Loader::Loader(fs::path disc, const ActorModels& models, std::function<void()> wake,
               stagekit::Formats formats)
    : actorModels_(models),
      formats_(std::move(formats)),
      queue_(wake),
      worlds_(std::move(wake)),
      hasGame_(!disc.empty()) {
    thread_ = std::thread([this, disc = std::move(disc)] { run(disc); });
}

Loader::~Loader() {
    queue_.stop();
    thread_.join();
}

std::vector<LoadEvent> Loader::takeEvents() {
    std::vector<LoadEvent> events = queue_.takeEvents();
    std::ranges::move(worlds_.takeEvents(), std::back_inserter(events));
    return events;
}

void Loader::openPlace(const PlaceName& name) {
    close();
    worlds_.open(name);
}

void Loader::open(const std::string& stage) {
    if (!hasGame_) {
        stagekit::fail("{} needs your game disc", stage);
    }
    close();
    requestedStage_ = stage;
    queue_.setStage([this, stage](unsigned request) { loadStage(stage, request); });
}

void Loader::close() {
    queue_.cancel();
    worlds_.close();
    requestedStage_.clear();
}

void Loader::afterWork(std::function<void()> done) {
    queue_.addProjectWork([done = std::move(done)](unsigned) { done(); });
}

void Loader::openCustom(const fs::path& folder) {
    close();
    queue_.setStage(
        [this, folder](unsigned request) { loadCustomStage(folder, std::nullopt, request); });
}

void Loader::rebuild(const fs::path& folder, std::vector<Object> models) {
    queue_.setStage([this, folder, models = std::move(models)](unsigned request) {
        loadCustomStage(folder, models, request);
    });
}

void Loader::buildAdded(const fs::path& folder, std::vector<Object> models,
                        level::RoomNumbers rooms) {
    queue_.setStage([this, folder, models = std::move(models),
                     rooms = std::move(rooms)](unsigned request) {
        const level::AddedModels added = level::buildAdded(folder, models, rooms, cache_.models);
        for (const std::string& problem : added.problems) {
            queue_.send(request, LoadFailed{problem});
        }
        std::vector<std::string> problems = added.problems;
        problems.insert(problems.end(), added.notes.begin(), added.notes.end());
        queue_.send(request,
                    AddedBuilt{std::make_shared<const AddedPreview>(stagePreviews_.added(added)),
                               std::move(problems)});
    });
}

void Loader::draftModels(const fs::path& folder, std::vector<Object> objects) {
    queue_.setDraft([this, folder, objects = std::move(objects)](unsigned request) {
        for (const Object& object : objects) {
            queue_.send(request,
                        ModelBuilt{stagePreviews_.model(cache_.models.load(folder, object))});
        }
    });
}

void Loader::bringModel(const fs::path& folder, const fs::path& file) {
    queue_.addQuery([this, folder, file](unsigned request) {
        queue_.send(request, ModelBrought{stageforge::bringModel(file, folder)});
    });
}

void Loader::openOwnBlend(const fs::path& folder, Surroundings around) {
    queue_.addQuery([this, folder, around = std::move(around)](unsigned request) {
        const Object& object = around.center;
        const std::string model = ownBlend(folder, object.model, cache_.models);
        const fs::path file = folder / model;
        attempt(request, "The room around it", [&] { showAround(folder, around, file); });
        queue_.send(request, OwnBlendReady{object.id, model, file});
    });
}

void Loader::showAround(const fs::path& folder, const Surroundings& around, const fs::path& blend) {
    std::vector<stagekit::PlacedModel> models = modelsAround(folder, around, cache_.models);
    if (game_ && around.room && !stage_.empty()) {
        const stagekit::Matrix seen = around.center.placement().matrix().inverse();
        for (auto& [name, model] : game_->room(stage_, *around.room).models) {
            models.push_back({std::move(model), seen});
        }
    }
    stagekit::showAround(blend, models);
}

void Loader::requestModels(const std::vector<Object>& objects) {
    for (const Object& object : objects) {
        if (object.isProp()) {
            worlds_.request(modelOf(object));
        }
    }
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

void Loader::setOwnFiles(const fs::path& folder) {
    queue_.addQuery([this, folder](unsigned) {
        ownFiles_ = folder;
        if (game_) {
            game_->setOwnFiles(folder);
        }
    });
}

void Loader::requestBaked(const std::string& stage) {
    ask("rooms with baked light", [this, stage](const GameWork& work) {
        baked_ = stage;
        sendBaked(work.request);
    });
}

void Loader::sendBaked(unsigned request) {
    std::vector<stagekit::RoomAssets> rooms;
    for (unsigned room = 0; game_->hasRoom(baked_, room); ++room) {
        stagekit::RoomAssets& assets = rooms.emplace_back(game_->room(baked_, room));
        for (auto& [name, model] : assets.models) {
            const std::string problem =
                takeDonors(model, game_->archive(stagekit::roomArchive(baked_, room)), name);
            if (!problem.empty()) {
                queue_.send(request, LoadFailed{problem});
            }
        }
    }
    const std::string home = stagekit::roomArchive(baked_, 0);
    const stagekit::Bytes* probes =
        rooms.empty() ? nullptr : game_->archive(home).find(stagekit::kProbesFile);
    if (probes != nullptr) {
        queue_.send(request, ProbesRead{stagekit::ProbeGrid::read(*probes)});
    }
    queue_.send(request, bakedData(std::move(rooms), donors_));
}

void Loader::requestFile(const std::string& key, const std::string& archive, std::size_t entry) {
    if (!hasGame_ || !claim(key)) {
        return;
    }
    queue_.addModel([this, key, archive, entry](unsigned request) {
        attempt(request, archive, [&] {
            const GameFile holder = resolveFile("", archive, stage_);
            ActorModel model;
            model.key = key;
            model.archive = archive;
            model.parts = {{game_->archive(holder.archive).entryName(entry), ""}};
            loadModel(model, request);
        });
    });
}

void Loader::readCreature(const fs::path& file) {
    queue_.addQuery([this, file](unsigned request) {
        attempt(request, file.filename().string(), [&] {
            auto creature = std::make_shared<const stagekit::Creature>(
                stagekit::Creature::read(stagekit::newestVersion(file)));
            queue_.send(request, loadCreature(creatureKey(file), *creature));
            queue_.send(request, CreatureRead{file, std::move(creature)});
        });
    });
}

void Loader::setEdits(const fs::path& root, const ModelEdits& edits, unsigned request) {
    edits_.set(root, edits, request);
    queue_.addQuery([](unsigned) {});
}

void Loader::setPacks(std::vector<fs::path> folders) {
    packs_.set(std::move(folders));
    queue_.addQuery([](unsigned) {});
}

void Loader::makeLooks(std::string items, const fs::path& assets, unsigned made) {
    queue_.addProjectWork([this, items = std::move(items), assets, made](unsigned request) {
        LooksMade out{.request = made};
        try {
            out.looks = stagekit::itemLooks(items, assets);
        } catch (const std::exception& error) {
            out.problem = error.what();
            queue_.send(request, LoadFailed{out.problem});
        }
        queue_.announce(std::move(out));
    });
}

void Loader::makeSound(const std::string& name, const std::optional<SoundEdit>& edit,
                       const fs::path& root) {
    if (isMusic(name)) {
        askForProject("sounds of the game", [name, edit, root](const GameWork& work) {
            work.announce(makeMusic(work.game.disc(), name, edit, root));
        });
        return;
    }
    queue_.addProjectWork([this, name, edit, root](unsigned) {
        queue_.announce(stageforge::makeSound(name, edit, root));
    });
}

void Loader::convert(const fs::path& from, const fs::path& to) {
    queue_.addQuery([this, from, to](unsigned) {
        queue_.announce(FileConverted{to, formats_.convert(from, to, {})});
    });
}

void Loader::copyPack(const fs::path& root, const fs::path& from) {
    queue_.addQuery([this, root, from](unsigned) {
        stagekit::requireNoLinks(from);
        const std::size_t pictures = stagekit::TexturePack::read(from).size();
        if (pictures == 0) {
            stagekit::fail("{} holds no pictures named like tex1_64x64_0123456789abcdef_14.png",
                           from.filename().string());
        }
        const std::string name = newPackName(root, from);
        fs::create_directories(packFolder(root, name).parent_path());
        fs::copy(from, packFolder(root, name), fs::copy_options::recursive);
        queue_.announce(PackCopied{root, {.name = name, .pictures = pictures}});
    });
}

void Loader::tellPackProblems(unsigned request) {
    for (const std::string& problem : packs_.takeProblems()) {
        queue_.send(request, LoadFailed{problem});
    }
}

template <typename Shown>
void Loader::sendPainted(unsigned request, Shown shown) {
    packs_.apply(shown);
    tellPackProblems(request);
    queue_.send(request, std::move(shown));
}

void Loader::sendRoom(unsigned room, unsigned request) {
    sendPainted(request, loadRoom(*game_, stage_, room, rooms_.at(room)));
}

void Loader::sendSky(unsigned request) {
    if (auto sky = loadSky(*game_, stage_)) {
        sendPainted(request, std::move(*sky));
    }
}

void Loader::applyPacks(unsigned request) {
    if (packs_.update() && game_) {
        showAgain(request);
    }
}

void Loader::showAgain(unsigned request) {
    for (const auto& [key, model] : std::map(shown_)) {
        loadModel(model, request);
    }
    for (const unsigned room : std::views::keys(rooms_)) {
        attempt(request, std::format("Room {}", room), [&] { sendRoom(room, request); });
    }
    if (!rooms_.empty()) {
        attempt(request, "Sky", [&] { sendSky(request); });
    }
    for (auto& preview : stagePreviews_.remakeDonors()) {
        queue_.send(request, ModelBuilt{std::move(preview)});
    }
    if (!baked_.empty()) {
        attempt(request, "rooms with baked light", [&] { sendBaked(request); });
    }
    tellPackProblems(request);
}

void Loader::openModel(const GameFile& file, const fs::path& previews) {
    ask("models of the game", [this, file, previews](const GameWork& work) {
        asset_ = withFolder(work.game, file);
        previews_ = previews;
        sendAsset(work.request);
    });
}

void Loader::openPaint(const GameFile& file, const ModelEdit& edit, const fs::path& root) {
    ask("models of the game", [file, edit, root](const GameWork& work) {
        PaintOpened out;
        try {
            out.base =
                std::make_shared<const PaintBase>(readPaintBase(work.game, file, edit, root));
        } catch (const std::exception& error) {
            out.problem = error.what();
        }
        work.send(std::move(out));
    });
}

void Loader::draftPaint(std::shared_ptr<const PaintBase> base, SharedPaint paint, PaintView view) {
    queue_.setDraft(
        [this, base = std::move(base), paint = std::move(paint), view](unsigned request) {
            sendPainted(request, paintedActor(*base, *paint, view));
        });
}

void Loader::sendAsset(unsigned request) {
    if (!isPicture(asset_)) {
        sendPainted(request, loadAsset(*game_, asset_));
    }
    queue_.send(request, ModelOpened{readDetails(*game_, asset_, previews_)});
}

void Loader::reloadUsers(const GameFile& file, unsigned request) {
    for (const auto& [key, model] : std::map(shown_)) {
        const bool uses = std::ranges::any_of(model.parts, [&](const ActorPart& part) {
            const GameFile source = resolveFile(part.file, model.archive, stage_);
            return source.archive == file.archive && source.file == nameOf(file);
        });
        if (uses) {
            loadModel(model, request);
        }
    }
    for (const auto& [room, place] : rooms_) {
        if (stagekit::roomArchive(stage_, room) == file.archive) {
            sendRoom(room, request);
        }
    }
    if (file == asset_) {
        sendAsset(request);
    }
}

void Loader::applyEdits(unsigned request) {
    if (!game_) {
        return;
    }
    const auto report = [&](const std::string& problem) {
        queue_.send(request, LoadFailed{problem});
    };
    EditedFilesMade result = edits_.apply(*game_, report);
    for (EditedFile& edited : result.files) {
        const GameFile file = edited.file;
        queue_.announce(std::move(edited));
        attempt(request, stemOf(file), [&] { reloadUsers(file, request); });
    }
    if (result.made) {
        queue_.announce(*result.made);
    }
}

LoadQueue::Task Loader::withGame(std::string_view what, GameTask task) {
    if (!hasGame_) {
        stagekit::fail("{} need the game disc", what);
    }
    return [this, task = std::move(task)](unsigned request) {
        if (game_) {
            task(GameWork{*game_, *pieces_, stage_, queue_, request});
        }
    };
}

void Loader::ask(std::string_view what, GameTask task) {
    queue_.addQuery(withGame(what, std::move(task)));
}

void Loader::askForProject(std::string_view what, GameTask task) {
    queue_.addProjectWork(withGame(what, std::move(task)));
}

void Loader::failUnbuilt(std::string_view what) const {
    stagekit::fail("the changed {} {}", what,
                   hasGame_ ? "is still being made or could not be made" : "needs the game disc");
}

void Loader::listArrivals(const std::string& stage, const fs::path& folder) {
    queue_.addQuery([this, stage, folder](unsigned request) {
        queue_.send(request, ArrivalList{stage, arrivalsIn(readScene(stage, folder))});
    });
}

Scene Loader::readScene(const std::string& stage, const fs::path& folder) {
    if (!level::isCustomStage(folder)) {
        if (!game_) {
            stagekit::fail("reading {} needs the game disc", stage);
        }
        return withChanges(level::openStage(game_->disc(), stage), folder);
    }
    const std::vector<Object> models = level::readOwnObjects(folder);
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
    attempt(request, model.archive, [&] {
        shown_[model.key] = model;
        sendPainted(request, loadActor(*game_, stage_, model));
    });
}

void Loader::loadPlants(unsigned request) {
    try {
        for (const Plant plant : kPlants) {
            queue_.send(request, loadPlant(*game_, plant));
        }
    } catch (const std::exception& error) {
        queue_.send(request, LoadFailed{error.what()});
    }
}

void Loader::loadActors(const Scene& scene, unsigned request) {
    loadPlants(request);
    for (const auto& [id, object] : scene.objects()) {
        const ActorModel* model = actorModels_.find(object);
        if (model != nullptr && queue_.claim(model->key, request)) {
            loadModel(*model, request);
        }
    }
}

void Loader::startStage() {
    shown_.clear();
    baked_.clear();
    donors_.forget();
}

void Loader::loadStage(const std::string& stage, unsigned request) {
    stage_ = stage;
    startStage();
    rooms_.clear();
    const Scene scene = level::openStage(game_->disc(), stage);
    auto offsets = roomOffsets(scene);
    queue_.send(request, scene);
    attempt(request, "Sky", [&] { sendSky(request); });
    for (const LayoutFile& file : scene.files()) {
        if (request != queue_.request()) {
            return;
        }
        if (!file.room) {
            continue;
        }
        const unsigned room = *file.room;
        attempt(request, std::format("Room {}", room), [&] {
            rooms_[room] = offsets[room];
            sendRoom(room, request);
        });
    }
    loadActors(scene, request);
    queue_.send(request, StageFinished{});
}

void Loader::loadCustomStage(const fs::path& folder,
                             const std::optional<std::vector<Object>>& models, unsigned request) {
    const std::vector<Object> objects = models ? *models : level::readOwnObjects(folder);
    const auto stage =
        std::make_shared<const level::CustomStage>(level::buildStage(folder, objects, cache_));
    const auto preview = std::make_shared<const StagePreview>(stagePreviews_.stage(*stage));
    std::optional<Scene> scene;
    if (!models) {
        scene = makeScene(*stage, objects);
    }
    stage_.clear();
    rooms_.clear();
    if (scene) {
        startStage();
    }
    queue_.send(request, StageBuilt{stage, preview, scene});
    for (const std::string& problem : stage->problems) {
        queue_.send(request, LoadFailed{problem});
    }
    if (scene && game_) {
        loadActors(*scene, request);
    }
    queue_.send(request, StageFinished{});
}

bool Loader::listActors() {
    auto actors =
        actorCatalogue(game_->disc(), [this] { return queue_.stopping() || queue_.hasTask(); });
    if (actors) {
        queue_.announce(ActorList{std::move(*actors)});
    }
    return actors.has_value();
}

bool Loader::listModels() {
    auto files =
        modelCatalogue(game_->disc(), [this] { return queue_.stopping() || queue_.hasTask(); });
    if (files) {
        queue_.announce(ModelList{std::move(*files)});
    }
    return files.has_value();
}

void Loader::listAssets() {
    try {
        if (actorsListed_) {
            listed_ = listModels();
        } else {
            actorsListed_ = listActors();
        }
    } catch (const std::exception& error) {
        queue_.announce(LoadFailed{error.what()});
        listed_ = true;
    }
}

Loader::OpenedDisc Loader::readDisc(const fs::path& disc) {
    if (!fs::exists(disc)) {
        stagekit::fail("{} is not there any more. Choose your game disc again", disc.string());
    }
    OpenedDisc out;
    try {
        out.game = std::make_unique<GameData>(disc);
    } catch (const std::exception& error) {
        const std::string_view reason = error.what();
        stagekit::fail(
            "{}. {}", reason.ends_with(kNoDisc) ? "That file is not a GameCube disc image" : reason,
            kRightDisc);
    }
    out.stages.names = level::stageNames(out.game->disc());
    if (out.stages.names.empty()) {
        stagekit::fail("That disc is of another game. {}", kRightDisc);
    }
    out.pieces = std::make_unique<PieceSource>(*out.game);
    out.sounds.names = musicOf(out.game->disc());
    out.effects.files = std::make_shared<const stagekit::ParticleFiles>(
        stagekit::readParticleFiles(out.game->disc()));
    if (!ownFiles_.empty()) {
        out.game->setOwnFiles(ownFiles_);
    }
    return out;
}

void Loader::useGame(OpenedDisc opened) {
    pieces_ = std::move(opened.pieces);
    game_ = std::move(opened.game);
    donors_.useGame(*game_);
    hasGame_ = true;
    queue_.announce(std::move(opened.stages));
    queue_.announce(std::move(opened.sounds));
    queue_.announce(std::move(opened.effects));
}

void Loader::changeDisc(const fs::path& disc, unsigned request) {
    OpenedDisc opened = readDisc(disc);
    if (std::ranges::find(opened.stages.names, stage_) == opened.stages.names.end()) {
        stage_.clear();
        rooms_.clear();
    }
    useGame(std::move(opened));
    actorsListed_ = false;
    listed_ = false;
    edits_.startAgain();
    applyEdits(request);
    loadPlants(request);
    showAgain(request);
    if (!asset_.archive.empty()) {
        attempt(request, stemOf(asset_), [&] { sendAsset(request); });
    }
}

void Loader::useDisc(const fs::path& disc, DiscUsed used) {
    queue_.addProjectWork([this, disc, used = std::move(used)](unsigned request) {
        std::string problem;
        try {
            changeDisc(disc, request);
        } catch (const std::exception& error) {
            problem = error.what();
        }
        queue_.announce(ErrandDone{[used, problem] { used(problem); }});
    });
}

void Loader::openDisc(const fs::path& disc) {
    StageList none;
    if (hasGame_) {
        try {
            useGame(readDisc(disc));
            return;
        } catch (const std::exception& error) {
            hasGame_ = false;
            none.problem = error.what();
        }
    }
    queue_.announce(std::move(none));
    queue_.announce(ActorList{knownActors()});
    listed_ = true;
}

void Loader::run(const fs::path& disc) {
    openDisc(disc);
    while (!queue_.stopping()) {
        if (const auto job = queue_.next(listed_)) {
            try {
                applyEdits(job->request);
                applyPacks(job->request);
                job->task(job->request);
            } catch (const std::exception& error) {
                queue_.send(job->request, LoadFailed{error.what()});
                queue_.send(job->request, StageFinished{});
            }
            queue_.finish();
        } else if (!listed_) {
            listAssets();
        }
    }
}

}  // namespace stageforge
