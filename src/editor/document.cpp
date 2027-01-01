#include "editor/document.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <format>
#include <map>
#include <ranges>
#include <sstream>
#include <utility>

#include "courage/level/creature_files.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/land_file.hpp"
#include "courage/level/mod_builder.hpp"
#include "courage/level/stage_edits.hpp"
#include "courage/level/stage_file.hpp"
#include "courage/level/stage_files.hpp"
#include "courage/mod/built_mod.hpp"
#include "courage/mod/creatures.hpp"
#include "courage/mod/mod_items.hpp"
#include "project/place_file.hpp"
#include "project/project_links.hpp"
#include "scene/building.hpp"
#include "scene/level.hpp"
#include "scene/place_edits.hpp"
#include "scene/room_plan.hpp"
#include "scene/switches.hpp"
#include "stagekit/formats/material_effect.hpp"
#include "stagekit/framework/script_modules.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kPlaces = "places";
constexpr std::string_view kMaps = "maps";
constexpr std::string_view kModels = "models";
constexpr std::string_view kWorldMap = ".world";
constexpr std::string_view kOutdated = ".outdated";

std::string newPrefix() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::format("new-{:x}-",
                       std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

void moveSaved(const Object& before, Object& after) {
    if (!after.saved || after.saved != before.saved) {
        return;
    }
    if (after.position != before.position) {
        after.saved->position = after.position - after.saved->offset;
    }
    for (std::size_t axis = 0; axis < after.angle.size(); ++axis) {
        const int turned = after.angle[axis] - before.angle[axis];
        after.saved->angle[axis] = static_cast<std::int16_t>(after.saved->angle[axis] + turned);
    }
}

std::vector<HomeMove> homeMoves(const Change& change) {
    std::vector<HomeMove> out;
    for (const Object& before : change.before) {
        const auto after = std::ranges::find(change.after, before.id, &Object::id);
        if (after != change.after.end() && castHome(before) != castHome(*after)) {
            out.push_back({before.name, castHome(before), castHome(*after)});
        }
    }
    return out;
}

std::vector<Object> objectsOf(const Scene& scene) {
    const auto objects = std::views::values(scene.objects());
    return {objects.begin(), objects.end()};
}

std::vector<Object> changedIn(const Scene& scene, const Scene& other) {
    std::vector<Object> out = objectsOf(scene);
    std::erase_if(out, [&](const Object& object) {
        const Object* same = other.find(object.id);
        return same != nullptr && *same == object;
    });
    return out;
}

Change changeBetween(const Scene& before, const Scene& after) {
    return {changedIn(before, after), changedIn(after, before)};
}

std::vector<HomeMove> reversed(std::vector<HomeMove> moves) {
    for (HomeMove& move : moves) {
        std::swap(move.from, move.to);
    }
    return moves;
}

std::set<std::string> readUnbuilt(const std::filesystem::path& file) {
    std::set<std::string> out;
    if (!std::filesystem::exists(file)) {
        return out;
    }
    std::istringstream lines(stagekit::readText(file));
    for (std::string stage; std::getline(lines, stage);) {
        out.insert(std::move(stage));
    }
    return out;
}

[[noreturn]] void failUnbuilt(const std::string& stage) {
    stagekit::fail("open {} and save it once more, it has changed since", stage);
}

}  // namespace

Document::Document(Loader& loader, const stagekit::IGame& game, level::Project projects,
                   std::filesystem::path previews, Animations::Play play)
    : loader_(loader),
      project_(std::move(projects)),
      animations_(loader, std::move(play)),
      contents_(loader, std::move(previews)),
      files_(project_.root(), game),
      builder_(loader, scene_) {
    refuseLinks(project_);
    needsBuild_ = std::filesystem::exists(outdatedFile());
    unbuilt_ = readUnbuilt(outdatedFile());
    contents_.setProject(files_.extensions(), readProjectEdits(project_.root()));
    contents_.track(undoLog_);
    undoLog_.track<Swaps>({.title = "an animation",
                           .scope = UndoScope::Stage,
                           .revision = [this] { return animations_.revision(); },
                           .read = [this]() -> const Swaps& { return animations_.swaps(); },
                           .write = [this](const Swaps& to) { animations_.setSwaps(to); }});
    loader_.worlds().use(game);
}

void Document::open(const std::string& stage) {
    if (const auto place = PlaceName::read(stage)) {
        loader_.openPlace(*place);
        return;
    }
    const std::filesystem::path folder = project_.folder(stage);
    if (level::isCustomStage(folder)) {
        loader_.openCustom(folder);
    } else {
        loader_.open(stage);
    }
}

void Document::setProject(level::Project projects) {
    refuseLinks(projects);
    ProjectEdits edits = readProjectEdits(projects.root());
    ProjectFiles files = files_.openedAt(projects.root());
    loader_.worlds().finishWrites();
    settleWrites();
    std::set<std::string> unbuilt = readUnbuilt(projects.root() / kOutdated);
    loader_.close();
    project_ = std::move(projects);
    files_ = std::move(files);
    needsBuild_ = std::filesystem::exists(outdatedFile());
    unbuilt_ = std::move(unbuilt);
    unwritten_.clear();
    contents_.setProject(files_.extensions(), std::move(edits));
    script_.close();
    undoLog_.restart(UndoScope::Project);
}

void Document::useNewDisc() {
    contents_.makeAgain();
    animations_.makeAgain();
    if (place_ == nullptr) {
        const auto objects = std::views::values(scene_.objects());
        loader_.requestModels({objects.begin(), objects.end()});
    }
}

void Document::useGame(const stagekit::IGame& game) {
    if (&game == &files_.game()) {
        loader_.worlds().listAgain();
        return;
    }
    files_.useGame(game);
    loader_.worlds().use(game);
    contents_.plugins().useExtensions(files_.extensions());
}

void Document::addDefaultPlugins() {
    contents_.plugins().addDefaults();
    contents_.save();
    undoLog_.restart(UndoScope::Project);
}

void Document::setScene(Scene scene, std::shared_ptr<const OpenPlace> place) {
    place_ = std::move(place);
    original_ = std::move(scene);
    scene_ = original_;
    history_ = {};
    builder_.clear();
    beforePreview_.clear();
    taken_.clear();
    touched_.clear();
    stood_.clear();
    addedPrefix_ = newPrefix();
    readable_ = false;
    animations_.open(folder(), {});
    undoLog_.restart(UndoScope::Stage);
    ++revision_;
}

void Document::loadChanges() {
    noteStageSaved();
    if (place_ != nullptr) {
        loadPlace();
        return;
    }
    const bool isGameStage = isOpen() && !level::isCustomStage(folder());
    if (isGameStage) {
        builder_.setGameStage(folder());
        for (Object& model : readAddedModels(folder(), scene_)) {
            model.id = scene_.nextId();
            scene_.add(std::move(model));
        }
    }
    level::StageEdits edits;
    if (isOpen() && std::filesystem::exists(editsFile())) {
        edits = readStageEdits(scene_, editsFile());
        scene_.replace(edits.change.before, edits.change.after);
        loader_.requestModels(edits.change.after);
    }
    if (isGameStage) {
        builder_.rebuildIfChanged();
    }
    animations_.open(folder(), std::move(edits.swaps));
    undoLog_.restart(UndoScope::Stage);
    readable_ = true;
}

std::filesystem::path Document::placeFile() const {
    const std::string name = isWorld() ? place_->name.game : place_->name.text();
    return stagekit::safePath(project_.root() / kPlaces, name + ".json");
}

std::filesystem::path Document::mapFolder() const {
    return stagekit::safePath(
        project_.root() / kMaps,
        isWorld() ? place_->name.game + std::string(kWorldMap) : place_->name.text());
}

void Document::loadPlace() {
    if (const std::filesystem::path file = placeFile(); std::filesystem::exists(file)) {
        const SavedPlace edits = readPlaceFile(file);
        loadStock(edits.originals);
        const std::vector<Object> props = addedProps(edits, scene_);
        loader_.requestModels(props);
        scene_.replace({}, props);
        const StockEdits stock = readStockEdits(original_, edits, *place_);
        scene_.replace(stock.change.before, stock.change.after);
        for (const auto& [id, taken] : taken_.objects()) {
            touched_.insert(taken.object);
        }
        if (stock.lost > 0) {
            stagekit::fail(
                "{} of your changes are to objects this game no longer has. {} keeps them, and "
                "saving this place is off",
                stock.lost, file.string());
        }
    }
    readable_ = true;
}

std::vector<Object> Document::addedProps(const stagekit::PlaceEdits& edits, Scene& scene) const {
    std::vector<Object> out;
    for (const stagekit::PlacedObject& added : edits.added) {
        out.push_back(propFrom(added, *place_));
        out.back().id = scene.nextId();
    }
    return out;
}

void Document::savePlace() {
    if (!readable_) {
        stagekit::fail("{} could not be read, and saving would replace it", placeFile().string());
    }
    finishPreview();
    noteUnbuilt(scene_.stage());
    const stagekit::PlaceEdits edits = editsBetween(original_, scene_, *place_);
    const stagekit::PlaceEdits named = editsBetween(original_, scene_, *place_, addedPrefix_);
    if (isWorld()) {
        writePlaceFile(placeFile(), edits, originalsOf(original_, scene_));
        loader_.worlds().writeLater(place_->name, named, mapFolder());
        unwritten_.insert_or_assign(mapFolder(), scene_.stage());
        noteStageSaved();
        history_.markSaved();
        return;
    }
    writePlaceFile(placeFile(), edits);
    noteStageSaved();
    loader_.worlds().write(place_->name, named, mapFolder());
    setBuilt(scene_.stage());
    history_.markSaved();
}

void Document::finishWrites() {
    loader_.worlds().finishWrites();
    settleWrites();
    const std::string problem =
        place_ != nullptr ? loader_.worlds().writeProblem(mapFolder()) : std::string();
    if (!problem.empty()) {
        stagekit::fail("the game's files could not be written: {}", problem);
    }
}

void Document::loadStock(const std::vector<stagekit::PlacedObject>& stock) {
    if (isWorld()) {
        (void)take(stock);
    }
}

std::vector<ObjectId> Document::take(const std::vector<stagekit::PlacedObject>& stock) {
    std::vector<ObjectId> out;
    std::vector<Object> fresh;
    for (const stagekit::PlacedObject& placed : stock) {
        if (const auto known = taken_.find(placed.id)) {
            out.push_back(*known);
            continue;
        }
        Object object = propFrom(placed, *place_);
        object.id = scene_.nextId();
        taken_.add(object);
        out.push_back(object.id);
        fresh.push_back(std::move(object));
    }
    original_.replace({}, fresh);
    scene_.replace({}, fresh);
    return out;
}

void Document::release(const std::set<ObjectId>& kept) {
    std::vector<Object> unused;
    for (const auto& [id, object] : original_.objects()) {
        if (!kept.contains(id) && !touched_.contains(id) && !previews(id)) {
            unused.push_back(object);
        }
    }
    for (const Object& object : unused) {
        stood_.erase(object.id);
        taken_.forget(object.prop->id);
    }
    original_.replace(unused, {});
    scene_.replace(unused, {});
}

Object Document::standing(const Object& stock, const stagekit::PlacedObject& at) const {
    Object out = propFrom(at, *place_);
    out.id = stock.id;
    out.file = stock.file;
    out.prop = stock.prop;
    return out;
}

bool Document::standAt(ObjectId id, const Stand& stand) {
    const Object* known = original_.find(id);
    if (!isWorld() || known == nullptr || touched_.contains(id) || previews(id)) {
        return false;
    }
    stagekit::PlacedObject at = *known->prop;
    at.position = stand.position;
    at.turn = stand.turn;
    at.scale = stand.scale;
    const std::vector<Object> moved{standing(*known, at)};
    if (moved.front() == *known) {
        return false;
    }
    original_.replace({}, moved);
    scene_.replace({}, moved);
    stood_.insert(id);
    return true;
}

bool Document::leaveStands(const std::set<ObjectId>& kept) {
    std::vector<Object> home;
    for (const ObjectId id : stood_) {
        if (!kept.contains(id) && !previews(id)) {
            const Object& stock = *original_.find(id);
            home.push_back(standing(stock, *stock.prop));
        }
    }
    for (const Object& object : home) {
        stood_.erase(object.id);
    }
    original_.replace({}, home);
    scene_.replace({}, home);
    return !home.empty();
}

void Document::bringHome(std::vector<Object>& before) {
    for (Object& object : before) {
        if (stood_.erase(object.id) > 0) {
            object = standing(object, *object.prop);
            original_.replace({}, {object});
            scene_.replace({}, {object});
        }
    }
}

std::optional<ObjectId> Document::named(std::string_view name) const {
    if (name.starts_with(addedPrefix_) && !addedPrefix_.empty()) {
        const std::string_view number = name.substr(addedPrefix_.size());
        ObjectId id = 0;
        const auto read = std::from_chars(number.data(), number.data() + number.size(), id);
        return read.ec == std::errc() && scene_.find(id) != nullptr ? std::optional(id)
                                                                    : std::nullopt;
    }
    return taken_.find(name);
}

void Document::requireOpen() const {
    if (!isOpen()) {
        stagekit::fail("open a stage first");
    }
}

void Document::requireCustom(std::string_view name) const {
    if (!isCustom()) {
        stagekit::fail("make a new stage first, then add {} to it", name);
    }
}

std::filesystem::path Document::outdatedFile() const { return project_.root() / kOutdated; }

bool Document::needsBuild() const {
    return needsBuild_ || std::ranges::any_of(unwritten_, [this](const auto& write) {
               return !loader_.worlds().writeProblem(write.first).empty();
           });
}

void Document::noteOutdated() {
    writeOutdated();
    needsBuild_ = true;
}

void Document::noteUnbuilt(const std::string& stage) {
    unbuilt_.insert(stage);
    noteOutdated();
}

void Document::setBuilt(const std::string& stage) {
    unbuilt_.erase(stage);
    writeOutdated();
}

void Document::writeOutdated() const {
    std::string text;
    for (const std::string& stage : unbuilt_) {
        text += stage + "\n";
    }
    stagekit::replaceText(outdatedFile(), text);
}

void Document::clearOutdated() const {
    if (!needsBuild_ && unbuilt_.empty()) {
        std::filesystem::remove(outdatedFile());
    }
}

bool Document::isBeingWritten(const std::string& stage) const {
    return std::ranges::any_of(unwritten_,
                               [&](const auto& write) { return write.second == stage; });
}

void Document::settleWrites() {
    if (unwritten_.empty() || loader_.worlds().writing()) {
        return;
    }
    for (const auto& [folder, stage] : std::map(unwritten_)) {
        if (loader_.worlds().writeProblem(folder).empty()) {
            unwritten_.erase(folder);
            setBuilt(stage);
        }
    }
    clearOutdated();
}

void Document::finishBuilds() {
    builder_.finishRemake();
    loader_.worlds().finishWrites();
    settleWrites();
}

stagekit::Mod Document::save() {
    if (!othersUnsaved() && !needsBuild()) {
        requireOpen();
    }
    const bool savesOthers = othersUnsaved() || needsBuild();
    noteOutdated();
    stagekit::Mod mod = saveAll(savesOthers);
    needsBuild_ = !std::ranges::all_of(
        unbuilt_, [this](const std::string& stage) { return isBeingWritten(stage); });
    clearOutdated();
    return mod;
}

stagekit::Mod Document::saveAll(bool savesOthers) {
    script_.save();
    if (!project_.isSaved()) {
        contents_.plugins().addDefaults();
    }
    if (place_ != nullptr) {
        contents_.save();
        if (!project_.isSaved()) {
            project_.setMod(project_.info().mod);
        }
        savePlace();
        requirePlacesWritten();
        return {};
    }
    if (isOpen() && (stageUnsaved() || !savesOthers || unbuilt_.contains(scene_.stage()) ||
                     project_.has(scene_.stage()))) {
        saveStage();
    }
    contents_.save();
    if (!project_.isSaved()) {
        project_.setMod(project_.info().mod);
    }
    buildChanged();
    if (files_.game().mods() == nullptr) {
        return {};
    }
    return writeMod();
}

void Document::buildChanged() {
    requirePlacesWritten();
    std::set<std::string> stages = unbuilt_;
    std::erase_if(stages, [this](const std::string& stage) { return isBeingWritten(stage); });
    stages.insert(project_.info().stages.begin(), project_.info().stages.end());
    for (const std::string& stage : stages) {
        const std::filesystem::path folder = project_.folder(stage);
        if (!std::filesystem::is_directory(folder)) {
            setBuilt(stage);
            continue;
        }
        if (!unbuilt_.contains(stage) && level::isBuilt(folder)) {
            continue;
        }
        const auto files = level::isCustomStage(folder)
                               ? level::buildClosedStage(folder, loader_.cache())
                               : std::nullopt;
        if (!files) {
            failUnbuilt(stage);
        }
        level::writeBuilt(folder, *files);
        if (!project_.has(stage)) {
            project_.add(stage);
        }
        setBuilt(stage);
    }
}

void Document::requirePlacesWritten() const {
    for (const std::string& stage : unbuilt_) {
        if (PlaceName::read(stage) && !isBeingWritten(stage)) {
            failUnbuilt(stage);
        }
    }
}

Writer Document::stageWriter() const {
    return [writeModels = builder_.writer(), original = original_, scene = savedScene(),
            swaps = animations_.swaps()](const std::filesystem::path& folder) {
        writeModels(folder);
        writeStageEdits(original, scene, swaps, folder / level::kStageEditsFile);
    };
}

Writer Document::placeWriter() const {
    return
        [file = inProject(placeFile()), edits = editsBetween(original_, scene_, *place_),
         originals =
             isWorld() ? originalsOf(original_, scene_) : std::vector<stagekit::PlacedObject>()](
            const std::filesystem::path& root) { writePlaceFile(root / file, edits, originals); };
}

std::string Document::inProject(const std::filesystem::path& file) const {
    return file.lexically_relative(project_.root()).generic_string();
}

void Document::noteStageSaved() {
    stageSaved_.clear();
    const auto note = [this](const std::filesystem::path& file) {
        stageSaved_[inProject(file)] = stateOf(file);
    };
    if (place_ != nullptr) {
        note(placeFile());
        return;
    }
    if (!isOpen()) {
        return;
    }
    for (const std::string_view name :
         {level::kStageEditsFile, level::kStageSettings, level::kAddedModels}) {
        note(folder() / name);
    }
    if (const std::filesystem::path models = folder() / kModels;
        std::filesystem::is_directory(models)) {
        for (const auto& entry : std::filesystem::directory_iterator(models)) {
            if (entry.path().extension() == level::kLandExtension) {
                note(entry.path());
            }
        }
    }
}

UnsavedWork Document::unsavedWork() const {
    UnsavedWork out{.madeFrom = contents_.unsavedFiles()};
    if (readable_ && stageUnsaved()) {
        out.stage = scene_.stage();
        out.madeFrom.insert(stageSaved_.begin(), stageSaved_.end());
    }
    if (script_.unsaved()) {
        out.script = script_.script()->name;
        out.madeFrom[inProject(script_.script()->file)] = script_.savedState();
    }
    return out;
}

Writer Document::unsavedWriter() const {
    std::vector<Writer> writers = contents_.unsavedWriters();
    const UnsavedWork work = unsavedWork();
    if (!work.script.empty()) {
        writers.push_back(script_.writer(project_.root()));
    }
    if (!work.stage.empty() && place_ != nullptr) {
        writers.push_back(placeWriter());
    } else if (!work.stage.empty()) {
        writers.push_back([write = stageWriter(), saved = folder(),
                           stage = work.stage](const std::filesystem::path& root) {
            std::filesystem::create_directories(root / stage);
            if (level::isCustomStage(saved)) {
                std::filesystem::copy_file(saved / level::kStageSettings,
                                           root / stage / level::kStageSettings);
            }
            write(root / stage);
        });
    }
    return [writers = std::move(writers)](const std::filesystem::path& root) {
        for (const Writer& write : writers) {
            write(root);
        }
    };
}

FileStates Document::changedSince(const std::filesystem::path& folder,
                                  const UnsavedWork& work) const {
    FileStates madeFrom = work.madeFrom;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(folder)) {
        const std::string name = entry.path().lexically_relative(folder).generic_string();
        if (entry.is_regular_file() && name != kKeptScript) {
            madeFrom.try_emplace(name, std::nullopt);
        }
    }
    FileStates out;
    for (const auto& [name, before] : madeFrom) {
        const FileState now = stateOf(stagekit::safePath(project_.root(), name));
        if (now != before && now != stateOf(folder / name)) {
            out[name] = now;
        }
    }
    return out;
}

void Document::takeBack(const std::filesystem::path& folder, const UnsavedWork& work) {
    ProjectEdits edits = readProjectEdits(project_.root(), folder);
    if (!work.stage.empty()) {
        place_ != nullptr ? takeBackPlace(folder / inProject(placeFile()))
                          : takeBackStage(folder / work.stage);
    }
    contents_.setEdits(std::move(edits));
    if (!work.script.empty()) {
        script_.takeBack(folder, project_.root());
    }
}

void Document::takeBackPlace(const std::filesystem::path& file) {
    const SavedPlace edits = readPlaceFile(file);
    loadStock(edits.originals);
    const StockEdits stock = readStockEdits(original_, edits, *place_);
    if (stock.lost > 0) {
        stagekit::fail("{} of them are to objects this game no longer has", stock.lost);
    }
    Scene kept = scene_;
    kept.replace(objectsOf(kept), objectsOf(original_));
    kept.replace({}, addedProps(edits, kept));
    kept.replace(stock.change.before, stock.change.after);
    showKept(std::move(kept));
}

void Document::takeBackStage(const std::filesystem::path& from) {
    Scene kept = scene_;
    kept.replace(objectsOf(kept), objectsOf(original_));
    std::vector<Object> models =
        level::isCustomStage(from) ? level::readOwnObjects(from) : readAddedModels(from, kept);
    for (Object& model : models) {
        model.id = kept.nextId();
    }
    kept.replace(ownObjects(kept), models);
    const level::StageEdits edits = readStageEdits(kept, from / level::kStageEditsFile);
    kept.replace(edits.change.before, edits.change.after);
    showKept(std::move(kept));
    animations_.setSwaps(edits.swaps);
}

void Document::showKept(Scene kept) {
    Change change = changeBetween(scene_, kept);
    const std::vector<Object> now = objectsOf(scene_);
    const std::vector<Object> wanted = objectsOf(kept);
    scene_ = std::move(kept);
    scene_.replace(wanted, now);
    apply(std::move(change));
}

void Document::saveStage() {
    if (!readable_) {
        stagekit::fail("{} could not be read, and saving would replace it", editsFile().string());
    }
    finishPreview();
    noteUnbuilt(scene_.stage());
    stageWriter()(folder());
    noteStageSaved();
    auto files = builder_.files(savedScene());
    files.merge(animations_.files());
    level::writeBuilt(folder(), files);
    project_.add(scene_.stage());
    setBuilt(scene_.stage());
    history_.markSaved();
    animations_.markSaved();
}

stagekit::Mod Document::projectMod() const {
    stagekit::Mod mod = readMod(project_, files_.extensions());
    mod.shaders = files_.workingShaders();
    mod.texturePacks = files_.packsOn();
    contents_.addTo(mod);
    return mod;
}

void Document::finish(stagekit::Mod& mod) const {
    stagekit::addModules(mod, files_.extensions().reader());
    contents_.addSceneParts(mod);
}

stagekit::Mod Document::draft() {
    stagekit::Mod mod = projectMod();
    mod.overrides.merge(animations_.files());
    if (!isOpen()) {
        finish(mod);
        return mod;
    }
    auto stage = std::ranges::find(mod.stages, scene_.stage(), &stagekit::StageMod::stage);
    if (stage == mod.stages.end()) {
        if (isCustom()) {
            finish(mod);
            return mod;
        }
        stage = mod.stages.insert(stage, {.stage = scene_.stage(), .title = scene_.stage()});
    }
    if (builder_.isRemade()) {
        for (auto& [file, data] : builder_.remade(savedScene())) {
            stage->overrides.insert_or_assign(file, std::move(data));
        }
    }
    for (const std::string& file : animations_.savedFiles()) {
        stage->overrides.erase(file);
    }
    level::placeScripts(*stage, folder(), files_.extensions(), scriptPlaces());
    stage->creatures = placedCreatures();
    std::erase_if(stage->creatures, [&](const stagekit::PlacedCreature& creature) {
        return !stagekit::hasCreature(stage->overrides, creature.archive);
    });
    finish(mod);
    return mod;
}

std::vector<stagekit::ScriptPlace> Document::scriptPlaces() const {
    std::vector<stagekit::ScriptPlace> out;
    for (const Object& object : std::views::values(scene_.objects())) {
        if (!object.script.empty() && !object.onlyInGame) {
            auto& place = out.emplace_back(stagekit::ScriptPlace{object.script,
                                                                 object.asSaved().position,
                                                                 object.scriptValues,
                                                                 placeLinks(object),
                                                                 {},
                                                                 {}});
            if (!object.isCreature()) {
                place.actor = object.name;
                place.room = scene_.files()[object.file].room;
            }
        }
    }
    stagekit::sortPlaces(out);
    return out;
}

std::vector<stagekit::PlacedCreature> Document::placedCreatures() const {
    std::vector<Object> out;
    for (const Object& object : std::views::values(scene_.objects())) {
        if (object.isCreature() && !object.onlyInGame) {
            out.push_back(object.asSaved());
        }
    }
    return level::placedCreatures(folder(), out);
}

std::vector<stagekit::PlaceLink> Document::placeLinks(const Object& object) const {
    std::vector<stagekit::PlaceLink> out;
    for (const auto& [name, method, id] : object.scriptLinks) {
        if (const Object* target = scene_.find(id)) {
            auto& link = out.emplace_back(
                stagekit::PlaceLink{name, method, target->asSaved().position, {}, {}});
            if (!target->isCreature()) {
                link.actor = target->name;
                link.room = scene_.files()[target->file].room;
            }
        }
    }
    return out;
}

stagekit::Mod Document::writeMod() const {
    contents_.requireBuilt();
    stagekit::Mod mod = projectMod();
    finish(mod);
    const stagekit::IGame& game = files_.game();
    stagekit::required(game.mods(), game).writeMod(stagekit::BuiltMod(mod), modFolder());
    return mod;
}

void Document::remakeMod() {
    const bool neededBuild = needsBuild_;
    noteOutdated();
    writeMod();
    needsBuild_ = neededBuild || othersUnsaved();
    clearOutdated();
}

void Document::setMod(const stagekit::ModInfo& mod) {
    project_.setMod(mod);
    if (!project_.info().stages.empty() && files_.game().mods() != nullptr) {
        remakeMod();
    }
}

void Document::leaveOut() {
    requireOpen();
    project_.leaveOut(scene_.stage());
    unbuilt_.erase(scene_.stage());
    remakeMod();
}

std::vector<std::string> Document::gameStages() const {
    std::vector<std::string> out = project_.info().stages;
    if (isOpen() && place_ == nullptr && !project_.has(scene_.stage())) {
        out.push_back(scene_.stage());
    }
    std::erase_if(out, [this](const std::string& stage) {
        return level::isCustomStage(project_.folder(stage));
    });
    return out;
}

void Document::watchFiles() {
    undoLog_.note();
    animations_.watch();
    contents_.watch(files_.assets(), gameStages());
    builder_.watch();
    settleWrites();
    script_.watch();
    creatureChecks_.watch(scene_, folder(), files_.extensions(), files_.revision(),
                          sounds().ownNames());
    files_.scan();
}

std::map<std::string, std::string> Document::materialEffects() const {
    std::map<std::string, std::string> shaders;
    for (const ShaderFile& shader : files_.shaders()) {
        if (shader.on) {
            shaders[shader.name] = shader.text;
        }
    }
    contents_.plugins().addShaders(shaders);
    std::map<std::string, std::string> out;
    for (const auto& [name, text] : shaders) {
        if (name.starts_with(stagekit::kMaterialEffects)) {
            out[name.substr(stagekit::kMaterialEffects.size())] = text;
        }
    }
    return out;
}

void Document::replaceScript(const std::filesystem::path& file, const std::string& from,
                             const std::string& to) {
    const std::string name = file.filename().string();
    if (const auto& open = script_.script(); script_.unsaved() && open->file == file) {
        stagekit::fail("save {} first, it is open in the Script tab", name);
    }
    if (stagekit::readText(file) != from) {
        stagekit::fail("{} has other changes since then, so it stays as it is", name);
    }
    stagekit::replaceText(file, to);
    script_.watch();
}

void Document::changeScript(std::string title, const std::filesystem::path& file,
                            std::string text) {
    const std::string before = stagekit::readText(file);
    if (text == before) {
        return;
    }
    replaceScript(file, before, text);
    undoLog_.note();
    undoLog_.add({.title = std::move(title),
                  .undo = [this, file, before, text] { replaceScript(file, text, before); },
                  .redo = [this, file, before, text] { replaceScript(file, before, text); }});
}

void Document::applyPacks() {
    if (packsSeen_ == files_.revision()) {
        return;
    }
    packsSeen_ = files_.revision();
    if (std::vector<std::filesystem::path> packs = files_.packsOn(); packs != shownPacks_) {
        shownPacks_ = packs;
        loader_.setPacks(std::move(packs));
    }
}

void Document::bringModel(const std::filesystem::path& file) {
    requireOpen();
    loader_.bringModel(folder(), file);
}

void Document::openInBlender(const Object& object) {
    if (!object.isModel() || object.land) {
        stagekit::fail("select one of your own models first");
    }
    Surroundings around{object, {}, scene_.files().at(object.file).room};
    for (const auto& [id, other] : scene_.objects()) {
        if (id != object.id && other.isModel() && other.file == object.file) {
            around.neighbours.push_back(other);
        }
    }
    loader_.openOwnBlend(folder(), std::move(around));
}

void Document::takeSky(const std::string& stage) {
    loader_.ask("skies of the game", [stage, folder = folder()](const GameWork& work) {
        work.send(SkyTaken{level::takeSky(work.game, stage, folder)});
    });
}

void Document::convertAsset(const std::string& path, const std::filesystem::path& to) {
    loader_.convert(files_.asset(path), to);
}

void Document::copyPack(const std::filesystem::path& from) {
    loader_.copyPack(files_.root(), from);
}

void Document::changed() {
    ++revision_;
    builder_.rebuildIfChanged();
}

void Document::moveCast(const std::vector<HomeMove>& moves) {
    if (contents_.cutscenes().moveHomes(scene_.stage(), moves)) {
        undoLog_.settle();
    }
}

void Document::apply(Change change) {
    bringHome(change.before);
    loader_.requestModels(change.after);
    undoLog_.note();
    const std::vector<HomeMove> moves = homeMoves(change);
    if (isWorld()) {
        for (const Object& object : change.before) {
            touched_.insert(object.id);
        }
        for (const Object& object : change.after) {
            touched_.insert(object.id);
        }
    }
    if (history_.apply(scene_, std::move(change))) {
        moveCast(moves);
        undoLog_.add({.scope = UndoScope::Stage,
                      .undo =
                          [this, back = reversed(moves)] {
                              history_.undo(scene_);
                              moveCast(back);
                          },
                      .redo =
                          [this, moves] {
                              history_.redo(scene_);
                              moveCast(moves);
                          }});
    }
    changed();
}

std::vector<ObjectId> Document::exchange(std::vector<Object> before, std::vector<Object> objects) {
    if (std::ranges::any_of(objects, [&](const Object& object) {
            return object.isProp() != (place_ != nullptr);
        })) {
        stagekit::fail("this belongs to another game");
    }
    finishPreview();
    Scene rest = scene_;
    rest.replace(before, {});
    std::vector<Object> added;
    std::vector<ObjectId> ids;
    std::map<ObjectId, ObjectId> copies;
    OwnWholes wholes(scene_);
    for (Object& object : objects) {
        const ObjectId id = scene_.nextId();
        copies[object.id] = id;
        object.id = id;
        object.slot.reset();
        object.saved.reset();
        object.onlyInGame = false;
        if (object.isProp()) {
            object = ownProp(object, wholes.nameFor(object.prop->whole));
        }
        if (object.isSpawn()) {
            numberArrival(object, rest, added);
        }
        if (object.land) {
            project_.addPaints(scene_.stage());
            object.model = freeLandFile(rest, added);
        }
        if (object.plan) {
            object.plan->number = freeRoomNumber(rest, added);
        }
        ids.push_back(object.id);
        added.push_back(std::move(object));
    }
    for (Object& object : added) {
        for (ScriptLink& link : object.scriptLinks) {
            if (const auto copy = copies.find(link.target); copy != copies.end()) {
                link.target = copy->second;
            }
        }
    }
    apply({std::move(before), std::move(added)});
    return ids;
}

void Document::remove(const std::vector<const Object*>& objects) {
    std::vector<Object> before;
    for (const Object* object : objects) {
        before.push_back(*object);
    }
    finishPreview();
    apply({std::move(before), {}});
}

void Document::edit(const std::vector<Object>& after) {
    preview(after);
    finishPreview();
}

void Document::putBack(const std::vector<ObjectId>& ids) {
    finishPreview();
    Change change;
    for (const ObjectId id : ids) {
        if (const Object* now = scene_.find(id)) {
            change.before.push_back(*now);
        }
        if (const Object* before = original_.find(id)) {
            change.after.push_back(*before);
        }
    }
    apply(std::move(change));
}

void Document::connect(ObjectId target, const std::vector<ObjectId>& sources) {
    finishPreview();
    if (const Object* object = scene_.find(target)) {
        apply(SwitchBoard(scene_).connect(scene_, *object, sources));
    }
}

std::vector<Object> Document::current(const std::vector<Object>& objects) const {
    std::vector<Object> out;
    for (const Object& object : objects) {
        if (const Object* found = scene_.find(object.id)) {
            out.push_back(*found);
        }
    }
    return out;
}

void Document::applyLive(const std::vector<Object>& objects) {
    for (const Object& object : objects) {
        const Object* known = scene_.find(object.id);
        if (known == nullptr || known->params != object.params) {
            loader_.requestModels({object});
            ++revision_;
        }
    }
    scene_.replace({}, objects);
}

void Document::forget(ObjectId id) {
    if (const Object* object = scene_.find(id)) {
        scene_.replace({*object}, {});
        ++revision_;
    }
}

void Document::leaveGame() {
    finishPreview();
    scene_.leaveGame();
    history_.leaveGame();
    ++revision_;
}

Scene Document::savedScene() const {
    Scene out = scene_;
    out.leaveGame();
    return out;
}

bool Document::previews(ObjectId id) const {
    return std::ranges::find(beforePreview_, id, &Object::id) != beforePreview_.end();
}

void Document::preview(const std::vector<Object>& changed) {
    std::vector<Object> after = changed;
    if (!std::ranges::equal(beforePreview_, after, {}, &Object::id, &Object::id)) {
        finishPreview();
    }
    std::vector<Object> before = current(after);
    if (before.size() != after.size() || before == after) {
        return;
    }
    if (beforePreview_.empty()) {
        beforePreview_ = std::move(before);
    }
    for (std::size_t index = 0; index < after.size(); ++index) {
        moveSaved(beforePreview_[index], after[index]);
    }
    loader_.requestModels(after);
    scene_.replace(after, after);
    builder_.draftRooms();
    ++revision_;
}

void Document::finishPreview() {
    std::vector<Object> before = std::exchange(beforePreview_, {});
    std::vector<Object> after = current(before);
    if (after != before) {
        apply({std::move(before), std::move(after)});
    }
}

std::string Document::undo() {
    finishPreview();
    std::string title = undoLog_.undo();
    changed();
    return title;
}

std::string Document::redo() {
    finishPreview();
    std::string title = undoLog_.redo();
    changed();
    return title;
}

std::filesystem::path Document::stageScript(std::string_view text) {
    requireOpen();
    stagekit::createStageScript(folder(), text);
    return stagekit::scriptFile(folder(), stagekit::kStageScript);
}

std::filesystem::path Document::actorScript(const std::string& actor, std::string_view text) {
    stagekit::createNamedScript(project_.root(), actor, text);
    files_.scan();
    return stagekit::scriptFile(project_.root(), actor);
}

std::filesystem::path Document::itemUse(const std::string& name, const std::string& from) {
    const std::filesystem::path uses = project_.root() / stagekit::kItemUses;
    const std::filesystem::path like = stagekit::scriptFile(uses, from);
    stagekit::createNamedScript(
        uses, name,
        std::filesystem::exists(like) ? stagekit::readText(like) : stagekit::readyUses().at(from));
    return stagekit::scriptFile(uses, name);
}

std::size_t Document::fileOf(int room) const {
    const std::vector<LayoutFile>& files = scene_.files();
    const auto wanted = room >= 0 ? std::optional(static_cast<unsigned>(room)) : std::nullopt;
    const auto found = std::ranges::find(files, wanted, &LayoutFile::room);
    return found != files.end() ? static_cast<std::size_t>(found - files.begin()) : 0;
}

std::size_t Document::roomFile(std::optional<unsigned> room) const {
    const auto found = std::ranges::find_if(scene_.files(), [&](const LayoutFile& file) {
        return file.room && (!room || file.room == room);
    });
    if (found == scene_.files().end()) {
        stagekit::fail("open a stage first");
    }
    return static_cast<std::size_t>(found - scene_.files().begin());
}

}  // namespace stageforge
