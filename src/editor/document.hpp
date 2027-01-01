#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "assets/loader.hpp"
#include "courage/level/project.hpp"
#include "courage/level/stage_edits.hpp"
#include "editor/animations.hpp"
#include "editor/creature_checks.hpp"
#include "editor/project_contents.hpp"
#include "editor/stage_builder.hpp"
#include "project/file_states.hpp"
#include "project/project_files.hpp"
#include "project/script_editor.hpp"
#include "project/undo_log.hpp"
#include "project/writer.hpp"
#include "scene/history.hpp"
#include "scene/level.hpp"
#include "scene/place.hpp"
#include "scene/taken_objects.hpp"
#include "stagekit/plugin/game.hpp"

namespace stageforge {

struct UnsavedWork {
    std::string stage;
    std::string script;
    FileStates madeFrom;
};

class Document {
public:
    Document(Loader& loader, const stagekit::IGame& game, level::Project projects,
             std::filesystem::path previews, Animations::Play play);

    void open(const std::string& stage);
    void setProject(level::Project projects);
    void useGame(const stagekit::IGame& game);
    void addDefaultPlugins();
    void setMod(const stagekit::ModInfo& mod);
    void setGame(const std::string& id) { project_.setGame(id); }
    void leaveOut();
    void setScene(Scene scene, std::shared_ptr<const OpenPlace> place = nullptr);
    void loadChanges();
    void setCustomStage(const StageBuilt& built) { builder_.setStage(folder(), built); }
    void setAdded(const AddedBuilt& built) { builder_.setProblems(built.problems); }
    [[nodiscard]] const std::vector<std::string>& stageProblems() const {
        return builder_.problems();
    }
    stagekit::Mod save();
    void finishWrites();
    [[nodiscard]] UnsavedWork unsavedWork() const;
    [[nodiscard]] Writer unsavedWriter() const;
    [[nodiscard]] FileStates changedSince(const std::filesystem::path& folder,
                                          const UnsavedWork& work) const;
    void takeBack(const std::filesystem::path& folder, const UnsavedWork& work);
    [[nodiscard]] stagekit::Mod draft();
    void remakeStage() { builder_.remake(); }
    [[nodiscard]] bool isStageRemade() const { return builder_.isRemade(); }
    [[nodiscard]] unsigned stageRemakes() const { return builder_.remakes(); }
    [[nodiscard]] std::vector<stagekit::ScriptPlace> scriptPlaces() const;
    [[nodiscard]] std::vector<stagekit::PlacedCreature> placedCreatures() const;
    [[nodiscard]] std::vector<stagekit::PlaceLink> placeLinks(const Object& object) const;
    [[nodiscard]] bool filesReady() const { return animations_.ready() && contents_.ready(); }
    void watchFiles();
    [[nodiscard]] std::map<std::string, std::string> materialEffects() const;
    void changeScript(std::string title, const std::filesystem::path& file, std::string text);
    void applyPacks();
    void copyPack(const std::filesystem::path& from);
    void convertAsset(const std::string& path, const std::filesystem::path& to);

    void bringModel(const std::filesystem::path& file);
    void openInBlender(const Object& object);
    void takeSky(const std::string& stage);
    void listArrivals(const std::string& stage) {
        loader_.listArrivals(stage, project_.folder(stage));
    }

    std::vector<ObjectId> insert(std::vector<Object> objects) {
        return exchange({}, std::move(objects));
    }
    std::vector<ObjectId> exchange(std::vector<Object> before, std::vector<Object> objects);
    void remove(const std::vector<const Object*>& objects);
    void edit(const std::vector<Object>& after);
    void putBack(const std::vector<ObjectId>& ids);
    [[nodiscard]] std::vector<ObjectId> take(const std::vector<stagekit::PlacedObject>& stock);
    void release(const std::set<ObjectId>& kept);
    [[nodiscard]] const TakenObjects& taken() const { return taken_; }
    bool standAt(ObjectId id, const Stand& stand);
    bool leaveStands(const std::set<ObjectId>& kept = {});
    [[nodiscard]] std::optional<ObjectId> named(std::string_view name) const;
    [[nodiscard]] const std::string& addedPrefix() const { return addedPrefix_; }
    void connect(ObjectId target, const std::vector<ObjectId>& sources);
    void preview(const std::vector<Object>& after);
    void finishPreview();
    void applyLive(const std::vector<Object>& objects);
    void forget(ObjectId id);
    void leaveGame();
    [[nodiscard]] ObjectId nextId() { return scene_.nextId(); }
    void startStep() { undoLog_.startStep(); }
    std::string undo();
    std::string redo();
    [[nodiscard]] bool canUndo() const { return undoLog_.canUndo(); }
    [[nodiscard]] bool canRedo() const { return undoLog_.canRedo(); }
    std::filesystem::path stageScript(std::string_view text);
    std::filesystem::path actorScript(const std::string& actor, std::string_view text);
    std::filesystem::path itemUse(const std::string& name, const std::string& from);

    [[nodiscard]] Animations& animations() { return animations_; }
    [[nodiscard]] ModelEditor& models() { return contents_.models(); }
    [[nodiscard]] const ModelEditor& models() const { return contents_.models(); }
    [[nodiscard]] SoundEditor& sounds() { return contents_.sounds(); }
    [[nodiscard]] const SoundEditor& sounds() const { return contents_.sounds(); }
    [[nodiscard]] TalkEditor& talks() { return contents_.talks(); }
    [[nodiscard]] PartEditor& menu() { return contents_.menu(); }
    [[nodiscard]] PartEditor& items() { return contents_.items(); }
    [[nodiscard]] PartEditor& missions() { return contents_.missions(); }
    [[nodiscard]] CutsceneEditor& cutscenes() { return contents_.cutscenes(); }
    [[nodiscard]] OwnEffects& effects() { return contents_.effects(); }
    [[nodiscard]] const OwnEffects& effects() const { return contents_.effects(); }
    [[nodiscard]] Plugins& plugins() { return contents_.plugins(); }
    [[nodiscard]] ItemShapes& itemShapes() { return contents_.itemShapes(); }
    [[nodiscard]] ScriptEditor& script() { return script_; }
    [[nodiscard]] const ScriptEditor& script() const { return script_; }
    [[nodiscard]] ProjectFiles& files() { return files_; }
    [[nodiscard]] const ProjectFiles& files() const { return files_; }
    [[nodiscard]] const CreatureChecks& creatureChecks() const { return creatureChecks_; }
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const Scene& original() const { return original_; }
    [[nodiscard]] const History& history() const { return history_; }
    [[nodiscard]] std::filesystem::path folder() const { return project_.folder(scene_.stage()); }
    [[nodiscard]] const level::Project& project() const { return project_; }
    [[nodiscard]] std::filesystem::path modFolder() const { return project_.modFolder(); }
    [[nodiscard]] const stagekit::IGame& game() const { return files_.game(); }
    [[nodiscard]] const std::shared_ptr<const OpenPlace>& place() const { return place_; }
    [[nodiscard]] std::filesystem::path mapFolder() const;
    [[nodiscard]] bool isOpen() const { return !scene_.stage().empty(); }
    [[nodiscard]] bool isReady(const std::string& stage) const {
        return readable_ && scene_.stage() == stage;
    }
    [[nodiscard]] std::shared_ptr<const level::CustomStage> customStage() const {
        return builder_.stage();
    }
    [[nodiscard]] bool isCustom() const { return builder_.isCustom(); }
    [[nodiscard]] Scene savedScene() const;
    [[nodiscard]] bool previews(ObjectId id) const;
    [[nodiscard]] bool previewing() const { return !beforePreview_.empty(); }
    [[nodiscard]] bool unsaved() const { return stageUnsaved() || othersUnsaved(); }
    [[nodiscard]] bool needsBuild() const;
    [[nodiscard]] bool isWriting() const { return !unwritten_.empty() && !needsBuild(); }
    void noteOutdated();
    void noteUnbuilt(const std::string& stage);
    void afterWork(std::function<void()> done) { loader_.afterWork(std::move(done)); }
    void finishBuilds();
    void useNewDisc();
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned editRevision() const {
        return revision_ + animations_.revision() + contents_.revision() + script_.edits();
    }
    void requireOpen() const;
    void requireCustom(std::string_view name) const;
    [[nodiscard]] std::size_t fileOf(int room) const;
    [[nodiscard]] std::size_t roomFile(std::optional<unsigned> room) const;

private:
    [[nodiscard]] std::filesystem::path editsFile() const {
        return folder() / level::kStageEditsFile;
    }
    [[nodiscard]] std::filesystem::path outdatedFile() const;
    [[nodiscard]] std::vector<Object> current(const std::vector<Object>& objects) const;
    stagekit::Mod writeMod() const;
    void remakeMod();
    [[nodiscard]] stagekit::Mod projectMod() const;
    void finish(stagekit::Mod& mod) const;
    [[nodiscard]] bool stageUnsaved() const {
        return history_.unsaved() || animations_.unsaved() || previewing();
    }
    [[nodiscard]] bool othersUnsaved() const { return contents_.unsaved() || script_.unsaved(); }
    [[nodiscard]] std::vector<std::string> gameStages() const;
    [[nodiscard]] stagekit::Mod saveAll(bool savesOthers);
    [[nodiscard]] Writer stageWriter() const;
    [[nodiscard]] Writer placeWriter() const;
    void noteStageSaved();
    [[nodiscard]] std::string inProject(const std::filesystem::path& file) const;
    void saveStage();
    void takeBackStage(const std::filesystem::path& from);
    void takeBackPlace(const std::filesystem::path& file);
    void showKept(Scene kept);
    void settleWrites();
    void writeOutdated() const;
    void clearOutdated() const;
    void setBuilt(const std::string& stage);
    [[nodiscard]] bool isBeingWritten(const std::string& stage) const;
    void requirePlacesWritten() const;
    void savePlace();
    void loadPlace();
    void loadStock(const std::vector<stagekit::PlacedObject>& stock);
    [[nodiscard]] std::vector<Object> addedProps(const stagekit::PlaceEdits& edits,
                                                 Scene& scene) const;
    [[nodiscard]] bool isWorld() const { return place_ != nullptr && place_->world != nullptr; }
    [[nodiscard]] std::filesystem::path placeFile() const;
    [[nodiscard]] Object standing(const Object& stock, const stagekit::PlacedObject& at) const;
    void bringHome(std::vector<Object>& before);
    void buildChanged();
    void replaceScript(const std::filesystem::path& file, const std::string& from,
                       const std::string& to);
    void moveCast(const std::vector<HomeMove>& moves);
    void apply(Change change);
    void changed();

    Loader& loader_;
    level::Project project_;
    Scene original_;
    Scene scene_;
    History history_;
    Animations animations_;
    ProjectContents contents_;
    ProjectFiles files_;
    std::vector<std::filesystem::path> shownPacks_;
    std::optional<unsigned> packsSeen_;
    ScriptEditor script_;
    StageBuilder builder_;
    std::shared_ptr<const OpenPlace> place_;
    CreatureChecks creatureChecks_;
    std::vector<Object> beforePreview_;
    TakenObjects taken_;
    std::set<ObjectId> touched_;
    std::set<ObjectId> stood_;
    std::string addedPrefix_;
    UndoLog undoLog_;
    bool readable_ = false;
    bool needsBuild_ = false;
    std::set<std::string> unbuilt_;
    std::map<std::filesystem::path, std::string> unwritten_;
    FileStates stageSaved_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
