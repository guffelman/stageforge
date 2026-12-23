#include "editor/document.hpp"

#include <algorithm>
#include <utility>

#include "assets/land_file.hpp"
#include "assets/stage_file.hpp"
#include "scene/exits.hpp"
#include "scene/project_file.hpp"
#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {

Document::Document(Loader& loader, Projects projects, Animations::Play play)
    : loader_(loader),
      projects_(std::move(projects)),
      animations_(loader, std::move(play)),
      builder_(loader, scene_) {}

void Document::open(const std::string& stage) {
    const std::filesystem::path folder = projects_.folder(stage);
    if (isCustomStage(folder)) {
        loader_.openCustom(folder);
    } else {
        loader_.open(stage);
    }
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
    Project project;
    if (isOpen() && std::filesystem::exists(projectFile())) {
        project = loadProject(scene_, projectFile());
        scene_.replace(project.change.before, project.change.after);
        loader_.requestModels(project.change.after);
    }
    animations_.open(folder(), std::move(project.swaps));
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

Mod Document::save(const IFramework& framework) {
    requireOpen();
    if (!readable_) {
        stagekit::fail("{} could not be read, and saving would replace it", projectFile().string());
    }
    finishPreview();
    if (isCustom()) {
        builder_.save();
    }
    saveProject(original_, scene_, animations_.swaps(), projectFile());
    history_.markSaved();
    animations_.markSaved();
    Mod mod;
    mod.stage = scene_.stage();
    mod.isNew = isCustom();
    mod.title = mod.isNew ? builder_.title() : mod.stage;
    mod.overrides = mod.isNew ? builder_.files() : exportLayouts(scene_);
    mod.overrides.merge(animations_.files());
    readScripts(folder(), scene_, mod);
    framework.writeMod(mod, modFolder());
    return mod;
}

void Document::watchFiles() {
    animations_.watch();
    builder_.watch();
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
        if (object.isSpawn()) {
            numberArrival(object, scene_, added);
        }
        if (object.land) {
            projects_.addPaints(scene_.stage());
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

void Document::preview(const std::vector<Object>& after) {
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
