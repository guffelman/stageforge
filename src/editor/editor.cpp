#include "editor/editor.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>
#include <utility>

#include "courage/level/stage_light.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"
#include "utility/overloaded.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr float kModelYaw = 0.45F;
constexpr float kModelPitch = -0.12F;

StartPoint inGame(StartPoint start, const OpenPlace& place) {
    start.position = place.inGame(start.position);
    if (start.camera) {
        start.camera->eye = place.inGame(start.camera->eye);
        start.camera->target = place.inGame(start.camera->target);
    } else {
        start.camera = cameraBehind(start.position, start.facing, 1);
    }
    return start;
}

void nameStage(const std::filesystem::path& folder, const std::string& title) {
    const std::filesystem::path file = folder / "models.json";
    nlohmann::json settings = stagekit::parseJson(stagekit::readText(file));
    settings["title"] = title;
    stagekit::replaceText(file, settings.dump(2) + "\n");
}

}  // namespace

Editor::Editor(Loader& loader, const ActorModels& actorModels, const stagekit::IGame& game,
               level::Project projects, PiecePaths pieces, std::filesystem::path previews,
               Animations::Play play)
    : loader_(loader),
      actorModels_(actorModels),
      document_(loader, game, std::move(projects), std::move(previews), std::move(play)),
      views_(document_.project().root()),
      world_(loader.worlds()),
      objects_(document_, world_),
      view_(document_.scene(), actorModels, &world_),
      picker_(document_.scene(), view_, &objects_),
      painter_(document_.scene(), view_),
      connections_(document_),
      selection_(document_.scene(), actorModels, [this] { finishTool(); }),
      navigator_(document_.scene(), view_, picker_, selection_),
      desk_(loader.worlds(), objects_, navigator_, selection_),
      handles_(document_, objects_, view_, picker_, selection_, navigator_.camera(),
               desk_.layers()),
      tools_(document_, view_, picker_, selection_, navigator_.camera()),
      shelf_(loader, document_, std::move(pieces)),
      pieceTool_(loader, document_, view_, shelf_),
      landTool_(loader, document_),
      paintTool_(loader, document_) {
    catalogue_.setCustomStages(document_.project().customStages());
}

IPointerTool& Editor::pointerTool() {
    switch (mode_) {
        case Mode::Pieces: return pieceTool_;
        case Mode::Land: return landTool_;
        case Mode::Barrier: return barrierTool_;
        case Mode::Point: return pointTool_;
        case Mode::Paint: return paintTool_;
        case Mode::Edit: break;
    }
    return handles_;
}

ShownMarks Editor::shown() {
    return {.scene = document_.revision(),
            .view = view_.looks(),
            .layers = desk_.layers().revision(),
            .selected = selection_.ids(),
            .hour = navigator_.hour(),
            .handles = pointerTool().instances()};
}

const ChangeList& Editor::changes() {
    changes_.update(document_);
    return changes_;
}

void Editor::setMode(Mode mode) {
    if (mode == mode_) {
        return;
    }
    if (mode == Mode::Paint) {
        paintTool_.start();
    }
    pointerTool().reset();
    selection_.clear();
    stopPaint();
    mode_ = mode;
}

void Editor::stopPaint() {
    if (mode_ == Mode::Paint) {
        paintTool_.stop();
        view_.showPaint(false);
    }
}

void Editor::finishTool() {
    if (mode_ != Mode::Edit) {
        pointerTool().reset();
        stopPaint();
        mode_ = Mode::Edit;
    }
}

void Editor::openProject(level::Project projects) {
    keepView();
    ProjectViews views(projects.root());
    std::vector<std::string> customStages = projects.customStages();
    document_.setProject(std::move(projects));
    arriving_.reset();
    setMode(Mode::Edit);
    setScene({});
    views_ = std::move(views);
    catalogue_.setCustomStages(std::move(customStages));
    shelf_.openLibrary();
}

bool Editor::openLast() {
    const std::string last =
        views_.stage().empty() ? document_.project().info().open : views_.stage();
    if (last.empty()) {
        return false;
    }
    open(last);
    return true;
}

bool Editor::openAgain() {
    if (!document_.isOpen() || document_.place() != nullptr || document_.unsaved() ||
        document_.models().isOpen()) {
        return false;
    }
    open(std::string(scene().stage()));
    return true;
}

StageView Editor::stageView() const {
    return view_.showsAsset() ? beforeModel_ : navigator_.stageView();
}

StartPoint Editor::startPoint() const {
    StartPoint start = navigator_.startPoint(stageView());
    const auto& place = document_.place();
    if (place == nullptr) {
        return start;
    }
    const stagekit::CameraView seen = navigator_.seen();
    start.camera = stagekit::CameraPose{seen.eye, seen.target, seen.fov};
    if (view_.weather() < place->weathers.size()) {
        start.weather = place->weathers[view_.weather()].name;
    }
    return inGame(std::move(start), *place);
}

StartPoint Editor::inFrontOf(const Object& object) const {
    StartPoint start = navigator_.inFrontOf(object, stageView());
    const auto& place = document_.place();
    return place != nullptr ? inGame(std::move(start), *place) : start;
}

void Editor::keepView() {
    preview_.stop();
    if (document_.isOpen()) {
        views_.keep(scene().stage(), stageView());
    }
    if (document_.project().isSaved()) {
        views_.write();
    }
}

void Editor::open(const std::string& stage) {
    closeModel();
    keepView();
    arriving_.reset();
    pointerTool().reset();
    document_.open(stage);
    setScene({});
}

void Editor::listOwnStages() { catalogue_.setCustomStages(document_.project().customStages()); }

void Editor::follow(const stagekit::ExitRecord& exit) {
    const level::Arrival arrival{exit.room, exit.spawn};
    if (exit.stage == scene().stage()) {
        navigator_.goToArrival(arrival);
        return;
    }
    open(exit.stage);
    arriving_ = arrival;
}

std::string Editor::create(const std::string& title) {
    const std::string name = document_.project().createStage();
    if (!title.empty()) {
        nameStage(document_.project().folder(name), title);
    }
    listOwnStages();
    open(name);
    return name;
}

void Editor::useGame(const stagekit::IGame& game) {
    if (document_.place() != nullptr && &game != &document_.game()) {
        if (document_.unsaved()) {
            stagekit::fail("save this place first, {} cannot open it", game.title());
        }
        keepView();
        setScene({});
    }
    document_.useGame(game);
}

void Editor::setQuality(const QualityStep& step) {
    lines_ = step.lines;
    view_.setShadowReach(step.shadowReach);
    world_.setDetail(
        {.nearer = step.detail, .mostPixels = step.mostPixels, .firstStep = step.firstStep});
    loader_.worlds().setFirstStep(step.firstStep);
}

void Editor::lookAround() {
    if (const auto& place = document_.place()) {
        if (world_.isOpen()) {
            lookAroundWorld();
        } else {
            const stagekit::Vec3& eye = navigator_.camera().eye();
            view_.setEye(eye);
            loader_.worlds().aim(place->inGame(eye), view_.sight());
        }
    }
}

void Editor::lookAroundWorld() {
    if (selection_.ids() != held_) {
        held_ = selection_.ids();
        if (!held_.empty()) {
            desk_.layers().select(std::nullopt);
            desk_.markers().select(std::nullopt);
        }
        objects_.release(held_);
    }
    const auto look = [&] {
        const Camera& camera = navigator_.camera();
        view_.setEye(camera.eye());
        world_.look(camera.eye(), view_.sight(), camera.forward(), camera.finest(lines_));
        world_.update();
    };
    look();
    desk_.follow(document_);
    if (desk_.update()) {
        look();
    }
}

void Editor::useModFiles() {
    loader_.setOwnFiles(document_.modFolder() / stagekit::kModOverrides);
    if (const Object* light = findLight(scene()); light != nullptr && light->light->baked) {
        loader_.requestBaked(scene().stage());
    }
}

void Editor::show(ObjectId id, const std::shared_ptr<const stagekit::LivePose>& pose) {
    if (const SceneView::Pose* shown = view_.pose(id); shown != nullptr && shown->heard == pose) {
        return;
    }
    SceneView::Pose next{pose, {}};
    for (const stagekit::LiveModel& model : pose->models) {
        const std::string& key =
            next.keys.emplace_back(std::format("{}#{}", model.archive, model.entry));
        if (!view_.hasModel(key)) {
            loader_.requestFile(key, model.archive, model.entry);
        }
    }
    view_.setPose(id, std::move(next));
}

void Editor::playClip(const GameFile& clip) {
    Animations& animations = document_.animations();
    const std::string key = selection_.modelKey();
    animations.play(key, clip);
    const bool isUsual =
        animations.find(key)->defaultClip == clip && !animations.swaps().contains(clip);
    const Object* object = selection_.object();
    view_.preview(object != nullptr && !isUsual ? std::optional(object->id) : std::nullopt);
}

void Editor::openModel(const GameFile& file) {
    preview_.stop();
    setMode(Mode::Edit);
    if (!view_.showsAsset()) {
        beforeModel_ = navigator_.stageView();
    }
    document_.models().open(file);
}

void Editor::closeModel() {
    if (mode_ == Mode::Paint) {
        setMode(Mode::Edit);
    }
    document_.models().close();
    if (view_.showsAsset()) {
        view_.showAsset(false);
        navigator_.goTo(beforeModel_);
    }
}

void Editor::showModel(const ActorData& model) {
    if (!document_.models().isOpen()) {
        return;
    }
    if (document_.models().details() == nullptr) {
        Camera& camera = navigator_.camera();
        camera.place(camera.eye(), kModelYaw, kModelPitch);
        camera.frame(model.bounds);
    }
    view_.showAsset(true);
}

void Editor::receive(LoadEvent event) {
    const Overloaded handler{
        [&](Scene& scene) { setScene(std::move(scene)); },
        [&](PlaceOpened& opened) { setScene(std::move(opened.scene), opened.place); },
        [&](PlaceList& list) { catalogue_.setPlaces(std::move(list.places)); },
        [&](StageBuilt& built) { setCustomStage(built); },
        [&](AddedBuilt& built) {
            document_.setAdded(built);
            view_.setAdded(*built.added);
        },
        [&](RegionRead& read) { world_.receive(read.block); },
        [&](PictureRead& read) { world_.receive(read); },
        [&](PlantsRead& read) { world_.receive(*read.block); },
        [](const PlantsDropped&) {},
        [&](ModelMissing& missing) { world_.miss(missing.model); },
        [&](ModelDropped& dropped) { view_.removeActor(dropped.model); },
        [](ErrandDone& done) {
            if (done.finish) {
                done.finish();
            }
        },
        [&](RoomData& room) { view_.addRoom(std::move(room)); },
        [&](ActorData& actor) { addActor(actor); },
        [&](ClipList& list) { document_.animations().setClipList(list); },
        [&](ClipLoaded& clip) { document_.animations().setClip(clip); },
        [&](ClipImported& clip) { document_.animations().useFile(clip); },
        [&](PiecePicked& picked) { pieceTool_.show(picked); },
        [&](PieceMade& piece) { tools_.addPiece(piece); },
        [&](ModelBuilt& built) { view_.addModel(built.model); },
        [&](PackCopied& copied) {
            if (copied.project == document_.project().root()) {
                document_.files().addPack(copied.pack);
            }
        },
        [&](FileConverted&) { document_.files().scan(); },
        [&](CreatureRead& read) { moves_.receive(read); },
        [&](PieceDrawn&) { shelf_.noteDrawn(); },
        [&](StageList& list) {
            catalogue_.setStages(std::move(list.names));
            shelf_.drawMissing();
        },
        [&](ActorList& list) { catalogue_.setActors(std::move(list.actors)); },
        [&](ModelList& list) { catalogue_.setModels(std::move(list.files)); },
        [&](ModelOpened& opened) { document_.models().show(opened); },
        [&](PaintOpened& opened) { paintTool_.show(opened); },
        [&](EditedFile& edited) { document_.models().setBuilt(edited); },
        [&](EditsMade& made) { document_.models().noteMade(made); },
        [&](SoundList& list) { catalogue_.setSounds(std::move(list.names)); },
        [&](SoundMade& made) { document_.sounds().show(made); },
        [&](SoundCopied& copied) { document_.sounds().useSource(copied); },
        [&](TalksMade& made) { document_.talks().show(made); },
        [&](ArchivesRead& read) { document_.cutscenes().show(read); },
        [&](EffectsRead& read) { document_.effects().setFiles(std::move(read.files)); },
        [&](LooksMade& made) { document_.itemShapes().show(made); },
        [&](SourceMade& made) { document_.models().useSource(made); },
        [&](ModelBrought& model) { tools_.addModel(model.file); },
        [&](OwnBlendReady& blend) { tools_.useBlend(blend); },
        [](ArrivalList&) {},
        [](SkyData&) {},
        [&](SkyTaken& sky) { tools_.setLight(std::move(sky.light)); },
        [&](ProbesRead& read) { view_.setProbes(std::move(read.grid)); },
        [&](StageFinished&) {
            view_.placeRooms();
            shelf_.drawMissing();
        },
        [](LoadFailed&) {},
        [](LoadNote&) {},
    };
    std::visit(handler, event);
}

void Editor::setScene(Scene scene, std::shared_ptr<const OpenPlace> place) {
    selection_.clear();
    held_.clear();
    pointerTool().reset();
    desk_.close();
    world_.close();
    document_.setScene(std::move(scene), place);
    if (place != nullptr && place->world != nullptr) {
        world_.open(place, document_.scene(), document_.taken());
        desk_.open(place);
    }
    view_.reset();
    view_.setPlace(place, document_.project().firstLight().day);
    document_.loadChanges();
    if (arriving_ && document_.isOpen()) {
        navigator_.goToArrival(*std::exchange(arriving_, std::nullopt));
    } else if (const StageView* view = views_.find(document_.scene().stage())) {
        navigator_.goTo(*view);
    } else if (world_.isOpen() && !world_.info().spots.empty()) {
        StageView view = desk_.travel().stopAt(world_.info().spots.front()).view;
        view.hour = navigator_.hour();
        navigator_.goTo(view);
    } else if (place != nullptr) {
        navigator_.lookOver(place->start);
    } else {
        navigator_.goToStart();
    }
}

void Editor::setCustomStage(const StageBuilt& built) {
    if (built.scene) {
        setMode(Mode::Edit);
        setScene(*built.scene);
    }
    document_.setCustomStage(built);
    view_.setCustomStage(*built.stage, *built.preview);
}

void Editor::addActor(const ActorData& actor) {
    if (actor.key == kAssetKey) {
        showModel(actor);
        return;
    }
    if (actor.key == kPaintKey) {
        view_.showPaint(mode_ == Mode::Paint);
        return;
    }
    view_.addActor(actor);
    world_.receive(actor);
    if (const ActorModel* model = actorModels_.byKey(actor.key)) {
        document_.animations().addActor(*model, actor);
    }
}

}  // namespace stageforge
