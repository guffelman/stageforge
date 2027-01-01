#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "courage/level/creature_files.hpp"
#include "courage/mod/mod.hpp"
#include "editor/cutscene_editor.hpp"
#include "editor/item_shapes.hpp"
#include "editor/mod_parts.hpp"
#include "editor/model_editor.hpp"
#include "editor/own_effects.hpp"
#include "editor/sound_editor.hpp"
#include "editor/talk_editor.hpp"
#include "project/file_states.hpp"
#include "project/part_editor.hpp"
#include "project/plugins.hpp"
#include "project/undo_log.hpp"
#include "project/writer.hpp"

namespace stageforge {

struct ProjectEdits {
    ModelEdits models;
    SoundEdits sounds;
    nlohmann::json talks;
    std::map<std::string, nlohmann::json> parts;
};

[[nodiscard]] ProjectEdits readProjectEdits(const std::filesystem::path& root);
[[nodiscard]] ProjectEdits readProjectEdits(const std::filesystem::path& root,
                                            const std::filesystem::path& newer);

class ProjectContents {
public:
    ProjectContents(Loader& loader, std::filesystem::path previews);
    ProjectContents(const ProjectContents&) = delete;
    ProjectContents& operator=(const ProjectContents&) = delete;

    void setProject(const stagekit::Extensions& extensions, ProjectEdits edits);
    void setEdits(ProjectEdits edits);
    void track(UndoLog& log);
    void save();
    void watch(const std::filesystem::path& assets, const std::vector<std::string>& gameStages);
    void addTo(stagekit::Mod& mod) const;
    void addSceneParts(stagekit::Mod& mod) const;
    void makeAgain();
    void requireBuilt() const;
    [[nodiscard]] bool ready() const;
    [[nodiscard]] bool unsaved() const;
    [[nodiscard]] unsigned revision() const;
    [[nodiscard]] std::vector<Writer> unsavedWriters() const;
    [[nodiscard]] FileStates unsavedFiles() const;

    [[nodiscard]] ModelEditor& models() { return models_; }
    [[nodiscard]] const ModelEditor& models() const { return models_; }
    [[nodiscard]] SoundEditor& sounds() { return sounds_; }
    [[nodiscard]] const SoundEditor& sounds() const { return sounds_; }
    [[nodiscard]] TalkEditor& talks() { return talks_; }
    [[nodiscard]] PartEditor& menu() { return menu_; }
    [[nodiscard]] PartEditor& items() { return items_; }
    [[nodiscard]] PartEditor& missions() { return missions_; }
    [[nodiscard]] CutsceneEditor& cutscenes() { return cutscenes_; }
    [[nodiscard]] OwnEffects& effects() { return effects_; }
    [[nodiscard]] const OwnEffects& effects() const { return effects_; }
    [[nodiscard]] Plugins& plugins() { return plugins_; }
    [[nodiscard]] const Plugins& plugins() const { return plugins_; }
    [[nodiscard]] ItemShapes& itemShapes() { return shapes_; }

private:
    struct TitledPart {
        std::string title;
        PartEditor* editor;
    };

    template <typename Use>
    void eachEditor(const Use& use) const {
        use(std::string(kModelEdits), models_);
        use(std::string(kSoundEdits), sounds_);
        use(talksPart().file(), talks_);
        for (const TitledPart& part : parts_) {
            use(part.editor->fileName(), *part.editor);
        }
    }
    void noteSaved();

    ModelEditor models_;
    SoundEditor sounds_;
    TalkEditor talks_;
    PartEditor menu_{menuPart()};
    PartEditor items_{itemsPart()};
    PartEditor missions_{missionsPart()};
    CutsceneEditor cutscenes_;
    OwnEffects effects_;
    Plugins plugins_;
    mutable level::CreatureCache rigs_;
    ItemShapes shapes_;
    std::array<TitledPart, 6> parts_;
    FileStates saved_;
};

}  // namespace stageforge
