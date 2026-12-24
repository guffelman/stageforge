#include "editor/document.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

#include "assets/land_file.hpp"
#include "assets/stage_file.hpp"
#include "editor/mod_builder.hpp"
#include "scene/exits.hpp"
#include "scene/scripts.hpp"
#include "scene/stage_edits.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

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

}  // namespace

ProjectEdits readProjectEdits(const std::filesystem::path& root) {
    return {readModelEdits(root / kModelEdits), readSoundEdits(root / kSoundEdits)};
}

Document::Document(Loader& loader, Project projects, std::filesystem::path previews,
                   Animations::Play play)
    : loader_(loader),
      project_(std::move(projects)),
      animations_(loader, std::move(play)),
      models_(loader, std::move(previews)),
      sounds_(loader),
      files_(project_.root()),
      builder_(loader, scene_) {
    ProjectEdits edits = readProjectEdits(project_.root());
    models_.setProject(project_.root(), std::move(edits.models));
    sounds_.setProject(project_.root(), std::move(edits.sounds));
}

void Document::open(const std::string& stage) {
    const std::filesystem::path folder = project_.folder(stage);
    if (isCustomStage(folder)) {
        loader_.openCustom(folder);
    } else {
        loader_.open(stage);
    }
}

void Document::setProject(Project projects) {
    ProjectEdits edits = readProjectEdits(projects.root());
    loader_.close();
    project_ = std::move(projects);
    models_.setProject(project_.root(), std::move(edits.models));
    sounds_.setProject(project_.root(), std::move(edits.sounds));
    files_.open(project_.root());
    script_.close();
}

void Document::setScene(Scene scene) {
    original_ = std::move(scene);
    scene_ = original_;
    history_ = {};
    builder_.clear();
    beforePreview_.clear();
    readable_ = false;
    animations_.open(folder(), {});
    ++revision_;
}

void Document::loadChanges() {
    const bool isGameStage = isOpen() && !isCustomStage(folder());
    if (isGameStage) {
        builder_.setGameStage(folder());
    }
    StageEdits edits;
    if (isOpen() && std::filesystem::exists(editsFile())) {
        edits = readStageEdits(scene_, editsFile());
        scene_.replace(edits.change.before, edits.change.after);
        loader_.requestModels(edits.change.after);
    }
    if (isGameStage) {
        for (Object& model : readAddedModels(folder(), scene_)) {
            model.id = scene_.nextId();
            scene_.add(std::move(model));
        }
        builder_.rebuildIfChanged();
    }
    animations_.open(folder(), std::move(edits.swaps));
    readable_ = true;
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

stagekit::Mod Document::save(const stagekit::IFramework& framework) {
    const bool othersUnsaved = models_.unsaved() || sounds_.unsaved() || script_.unsaved();
    if (!othersUnsaved) {
        requireOpen();
    }
    script_.save();
    if (isOpen() && (stageUnsaved() || !othersUnsaved || project_.has(scene_.stage()))) {
        saveStage();
    }
    models_.save();
    sounds_.save();
    if (!project_.isSaved()) {
        project_.setMod(project_.info().mod);
    }
    return writeMod(framework);
}

void Document::saveStage() {
    if (!readable_) {
        stagekit::fail("{} could not be read, and saving would replace it", editsFile().string());
    }
    finishPreview();
    builder_.save();
    const Scene scene = savedScene();
    writeStageEdits(original_, scene, animations_.swaps(), editsFile());
    history_.markSaved();
    animations_.markSaved();
    auto files = builder_.files(scene);
    files.merge(animations_.files());
    writeBuilt(folder(), files);
    project_.add(scene_.stage());
}

stagekit::Mod Document::projectMod() const {
    stagekit::Mod mod = readMod(project_);
    mod.shaders = files_.workingShaders();
    mod.texturePacks = files_.packsOn();
    mod.overrides = models_.files();
    mod.sounds = sounds_.files();
    return mod;
}

stagekit::Mod Document::draft() const {
    stagekit::Mod mod = projectMod();
    mod.overrides.merge(animations_.files());
    if (!isOpen()) {
        return mod;
    }
    auto stage = std::ranges::find(mod.stages, scene_.stage(), &stagekit::StageMod::stage);
    if (stage == mod.stages.end()) {
        if (isCustom()) {
            return mod;
        }
        stage = mod.stages.insert(stage, {.stage = scene_.stage(), .title = scene_.stage()});
    }
    for (const std::string& file : animations_.savedFiles()) {
        stage->overrides.erase(file);
    }
    placeScripts(*stage, folder(), scriptPlaces());
    return mod;
}

std::vector<stagekit::ScriptPlace> Document::scriptPlaces() const {
    std::vector<stagekit::ScriptPlace> out;
    for (const Object& object : std::views::values(scene_.objects())) {
        if (!object.script.empty() && !object.onlyInGame) {
            out.push_back({object.script, object.asSaved().position});
        }
    }
    sortPlaces(out);
    return out;
}

stagekit::Mod Document::writeMod(const stagekit::IFramework& framework) const {
    models_.requireBuilt();
    sounds_.requireBuilt();
    stagekit::Mod mod = projectMod();
    framework.writeMod(mod, modFolder());
    return mod;
}

void Document::setMod(const stagekit::ModInfo& mod, const stagekit::IFramework& framework) {
    project_.setMod(mod);
    if (!project_.info().stages.empty()) {
        writeMod(framework);
    }
}

void Document::leaveOut(const stagekit::IFramework& framework) {
    requireOpen();
    project_.leaveOut(scene_.stage());
    writeMod(framework);
}

void Document::watchFiles() {
    animations_.watch();
    models_.watch();
    sounds_.watch();
    builder_.watch();
    files_.scan();
    script_.watch();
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

void Document::takeSky(const std::string& stage) {
    loader_.ask("skies of the game", [stage, folder = folder()](const GameWork& work) {
        work.send(SkyTaken{stageforge::takeSky(work.game, stage, folder)});
    });
}

void Document::copyPack(const std::filesystem::path& from) {
    loader_.copyPack(files_.root(), from);
}

void Document::changed() {
    ++revision_;
    builder_.rebuildIfChanged();
}

void Document::apply(Change change) {
    loader_.requestModels(change.after);
    history_.apply(scene_, std::move(change));
    changed();
}

std::vector<ObjectId> Document::insert(std::vector<Object> objects) {
    finishPreview();
    std::vector<Object> added;
    std::vector<ObjectId> ids;
    for (Object& object : objects) {
        object.id = scene_.nextId();
        object.slot.reset();
        object.saved.reset();
        object.onlyInGame = false;
        if (object.isSpawn()) {
            numberArrival(object, scene_, added);
        }
        if (object.land) {
            project_.addPaints(scene_.stage());
            object.model = freeLandFile(scene_, added);
        }
        ids.push_back(object.id);
        added.push_back(std::move(object));
    }
    apply({{}, std::move(added)});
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
    ++revision_;
}

void Document::finishPreview() {
    std::vector<Object> before = std::exchange(beforePreview_, {});
    std::vector<Object> after = current(before);
    if (after != before) {
        apply({std::move(before), std::move(after)});
    }
}

void Document::undo() {
    finishPreview();
    history_.undo(scene_);
    changed();
}

void Document::redo() {
    finishPreview();
    history_.redo(scene_);
    changed();
}

std::filesystem::path Document::stageScript(std::string_view text) {
    requireOpen();
    createStageScript(folder(), text);
    return scriptFile(folder(), kStageScript);
}

std::filesystem::path Document::actorScript(const std::string& actor, std::string_view text) {
    createActorScript(project_.root(), actor, text);
    files_.scan();
    return scriptFile(project_.root(), actor);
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
