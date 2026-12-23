#include "editor/document.hpp"

#include <utility>

#include "scene/layout_patch.hpp"
#include "scene/project_file.hpp"
#include "scene/scripts.hpp"
#include "stagekit/formats/layout.hpp"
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
    beforePreview_.reset();
    readable_ = false;
    animations_.open(folder(), {});
    ++revision_;
}

void Document::loadChanges() {
    Project project;
    if (!scene_.stage().empty() && std::filesystem::exists(projectFile())) {
        project = loadProject(scene_, projectFile());
        scene_.replace(project.change.before, project.change.after);
        loader_.requestModels(project.change.after);
    }
    animations_.open(folder(), std::move(project.swaps));
    readable_ = true;
}

Mod Document::save(const IFramework& framework) {
    if (scene_.stage().empty()) {
        stagekit::fail("open a stage first");
    }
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
    framework.writeMod(mod, folder() / "mod");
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

ObjectId Document::insert(Object object, std::size_t file) {
    finishPreview();
    const ObjectId id = scene_.nextId();
    object.id = id;
    object.file = file;
    object.slot.reset();
    apply({{}, {std::move(object)}});
    return id;
}

void Document::remove(ObjectId id) {
    finishPreview();
    if (const Object* object = scene_.find(id)) {
        apply({{*object}, {}});
    }
}

void Document::edit(const Object& after) {
    preview(after);
    finishPreview();
}

void Document::preview(const Object& after) {
    if (beforePreview_ && beforePreview_->id != after.id) {
        finishPreview();
    }
    const Object* current = scene_.find(after.id);
    if (current == nullptr || *current == after) {
        return;
    }
    if (!beforePreview_) {
        beforePreview_ = *current;
    }
    loader_.requestModels({after});
    scene_.replace({after}, {after});
    ++revision_;
}

void Document::finishPreview() {
    if (const auto before = std::exchange(beforePreview_, std::nullopt)) {
        const Object after = *scene_.find(before->id);
        if (after != *before) {
            apply({{*before}, {after}});
        }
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
    if (scene_.stage().empty()) {
        stagekit::fail("open a stage first");
    }
    createStageScript(folder(), text);
    return scriptFile(folder(), kStageScript);
}

std::optional<std::size_t> Document::findFile(std::string_view list,
                                              std::optional<unsigned> room) const {
    for (std::size_t file = 0; file < scene_.files().size(); ++file) {
        const LayoutFile& layout = scene_.files()[file];
        if (!layout.room || (room && layout.room != room)) {
            continue;
        }
        if (list == kModelList || stagekit::Layout::read(layout.original).find(list) != nullptr) {
            return file;
        }
    }
    return std::nullopt;
}

}  // namespace stageforge
