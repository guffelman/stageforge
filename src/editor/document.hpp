#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

    void takeSky(const std::string& stage) { loader_.takeSky(stage, folder()); }
    void listArrivals(const std::string& stage) {
        loader_.listArrivals(stage, projects_.folder(stage));
    }

    std::vector<ObjectId> insert(std::vector<Object> objects);
    void remove(const std::vector<const Object*>& objects);
    void edit(const std::vector<Object>& after);
    void preview(const std::vector<Object>& after);
    void finishPreview();
    void undo();
    void redo();
    std::filesystem::path stageScript(std::string_view text);

    [[nodiscard]] Animations& animations() { return animations_; }
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const History& history() const { return history_; }
    [[nodiscard]] std::filesystem::path folder() const { return projects_.folder(scene_.stage()); }
    [[nodiscard]] const Projects& projects() const { return projects_; }
    [[nodiscard]] std::filesystem::path modFolder() const { return folder() / kModFolder; }
    [[nodiscard]] bool isOpen() const { return !scene_.stage().empty(); }
    [[nodiscard]] bool isCustom() const { return builder_.active(); }
    [[nodiscard]] bool previewing() const { return !beforePreview_.empty(); }
    [[nodiscard]] bool unsaved() const {
        return history_.unsaved() || animations_.unsaved() || previewing();
    }
    [[nodiscard]] unsigned revision() const { return revision_; }
    void requireCustom(std::string_view name) const;
    [[nodiscard]] std::size_t roomFile(std::optional<unsigned> room) const;

private:
    [[nodiscard]] std::filesystem::path projectFile() const { return folder() / kProjectFile; }
    [[nodiscard]] std::vector<Object> current(const std::vector<Object>& objects) const;
    void apply(Change change);
    void requireOpen() const;
    void changed();

    Loader& loader_;
    Projects projects_;
    Scene original_;
    Scene scene_;
    History history_;
    Animations animations_;
    StageBuilder builder_;
    std::vector<Object> beforePreview_;
    bool readable_ = false;
    unsigned revision_ = 0;
};

}  // namespace stageforge
