#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "assets/loader.hpp"
#include "editor/animations.hpp"
#include "editor/projects.hpp"
#include "editor/stage_builder.hpp"
#include "play/framework.hpp"
#include "scene/history.hpp"
#include "scene/project_file.hpp"

namespace stageforge {

class Document {
public:
    Document(Loader& loader, Projects projects, Animations::Play play);

    void open(const std::string& stage);
    void setScene(Scene scene);
    void loadChanges();
    void setCustomStage(const StageBuilt& built) { builder_.setStage(folder(), built); }
    Mod save(const IFramework& framework);
    void watchFiles();

    void listArrivals(const std::string& stage) {
        loader_.listArrivals(stage, projects_.folder(stage));
    }

    ObjectId insert(Object object, std::size_t file);
    void remove(ObjectId id);
    void edit(const Object& after);
    void preview(const Object& after);
    void finishPreview();
    void undo();
    void redo();
    std::filesystem::path stageScript(std::string_view text);

    [[nodiscard]] Animations& animations() { return animations_; }
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const History& history() const { return history_; }
    [[nodiscard]] std::filesystem::path folder() const { return projects_.folder(scene_.stage()); }
    [[nodiscard]] const Projects& projects() const { return projects_; }
    [[nodiscard]] bool isCustom() const { return builder_.active(); }
    [[nodiscard]] bool previewing() const { return beforePreview_.has_value(); }
    [[nodiscard]] bool unsaved() const { return history_.unsaved() || animations_.unsaved(); }
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] std::size_t roomFile(std::optional<unsigned> room) const;

private:
    [[nodiscard]] std::filesystem::path projectFile() const { return folder() / kProjectFile; }
    void apply(Change change);
    void changed();

    Loader& loader_;
    Projects projects_;
    Scene original_;
    Scene scene_;
    History history_;
    Animations animations_;
    StageBuilder builder_;
    std::optional<Object> beforePreview_;
    bool readable_ = false;
    unsigned revision_ = 0;
};

}  // namespace stageforge
