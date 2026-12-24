#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "assets/loader.hpp"
#include "editor/animations.hpp"
#include "editor/model_editor.hpp"
#include "editor/project.hpp"
#include "editor/project_files.hpp"
#include "editor/script_editor.hpp"
#include "editor/sound_editor.hpp"
#include "editor/stage_builder.hpp"
#include "scene/history.hpp"
#include "scene/stage_edits.hpp"
#include "stagekit/framework/framework.hpp"

namespace stageforge {

struct ProjectEdits {
    ModelEdits models;
    SoundEdits sounds;
};

[[nodiscard]] ProjectEdits readProjectEdits(const std::filesystem::path& root);

class Document {
public:
    Document(Loader& loader, Project projects, std::filesystem::path previews,
             Animations::Play play);

    void open(const std::string& stage);
    void setProject(Project projects);
    void setMod(const stagekit::ModInfo& mod, const stagekit::IFramework& framework);
    void leaveOut(const stagekit::IFramework& framework);
    void setScene(Scene scene);
    void loadChanges();
    void setCustomStage(const StageBuilt& built) { builder_.setStage(folder(), built); }
    stagekit::Mod save(const stagekit::IFramework& framework);
    [[nodiscard]] stagekit::Mod draft() const;
    [[nodiscard]] std::vector<stagekit::ScriptPlace> scriptPlaces() const;
    [[nodiscard]] bool filesReady() const {
        return animations_.ready() && models_.ready() && sounds_.ready();
    }
    void watchFiles();
    void applyPacks();
    void copyPack(const std::filesystem::path& from);

    void takeSky(const std::string& stage);
    void listArrivals(const std::string& stage) {
        loader_.listArrivals(stage, project_.folder(stage));
    }

    std::vector<ObjectId> insert(std::vector<Object> objects);
    void remove(const std::vector<const Object*>& objects);
    void edit(const std::vector<Object>& after);
    void preview(const std::vector<Object>& after);
    void finishPreview();
    void applyLive(const std::vector<Object>& objects);
    void forget(ObjectId id);
    void leaveGame();
    [[nodiscard]] ObjectId nextId() { return scene_.nextId(); }
    void undo();
    void redo();
    std::filesystem::path stageScript(std::string_view text);
    std::filesystem::path actorScript(const std::string& actor, std::string_view text);

    [[nodiscard]] Animations& animations() { return animations_; }
    [[nodiscard]] ModelEditor& models() { return models_; }
    [[nodiscard]] const ModelEditor& models() const { return models_; }
    [[nodiscard]] SoundEditor& sounds() { return sounds_; }
    [[nodiscard]] const SoundEditor& sounds() const { return sounds_; }
    [[nodiscard]] ScriptEditor& script() { return script_; }
    [[nodiscard]] const ScriptEditor& script() const { return script_; }
    [[nodiscard]] ProjectFiles& files() { return files_; }
    [[nodiscard]] const ProjectFiles& files() const { return files_; }
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const Scene& original() const { return original_; }
    [[nodiscard]] const History& history() const { return history_; }
    [[nodiscard]] std::filesystem::path folder() const { return project_.folder(scene_.stage()); }
    [[nodiscard]] const Project& project() const { return project_; }
    [[nodiscard]] std::filesystem::path modFolder() const { return project_.modFolder(); }
    [[nodiscard]] bool isOpen() const { return !scene_.stage().empty(); }
    [[nodiscard]] bool isCustom() const { return builder_.isCustom(); }
    [[nodiscard]] Scene savedScene() const;
    [[nodiscard]] bool previews(ObjectId id) const;
    [[nodiscard]] bool previewing() const { return !beforePreview_.empty(); }
    [[nodiscard]] bool unsaved() const {
        return stageUnsaved() || models_.unsaved() || sounds_.unsaved() || script_.unsaved();
    }
    [[nodiscard]] unsigned revision() const { return revision_; }
    void requireOpen() const;
    void requireCustom(std::string_view name) const;
    [[nodiscard]] std::size_t fileOf(int room) const;
    [[nodiscard]] std::size_t roomFile(std::optional<unsigned> room) const;

private:
    [[nodiscard]] std::filesystem::path editsFile() const { return folder() / kStageEditsFile; }
    [[nodiscard]] std::vector<Object> current(const std::vector<Object>& objects) const;
    stagekit::Mod writeMod(const stagekit::IFramework& framework) const;
    [[nodiscard]] stagekit::Mod projectMod() const;
    [[nodiscard]] bool stageUnsaved() const {
        return history_.unsaved() || animations_.unsaved() || previewing();
    }
    void saveStage();
    void apply(Change change);
    void changed();

    Loader& loader_;
    Project project_;
    Scene original_;
    Scene scene_;
    History history_;
    Animations animations_;
    ModelEditor models_;
    SoundEditor sounds_;
    ProjectFiles files_;
    std::vector<std::filesystem::path> shownPacks_;
    std::optional<unsigned> packsSeen_;
    ScriptEditor script_;
    StageBuilder builder_;
    std::vector<Object> beforePreview_;
    bool readable_ = false;
    unsigned revision_ = 0;
};

}  // namespace stageforge
