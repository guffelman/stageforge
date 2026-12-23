#pragma once

#include <string>

#include "editor/document.hpp"
#include "editor/handles.hpp"
#include "editor/navigator.hpp"
#include "editor/object_tools.hpp"
#include "editor/projects.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"

namespace stageforge {

class Editor {
public:
    Editor(Loader& loader, const ActorModels& actorModels, Projects projects,
           Animations::Play play);
    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void open(const std::string& stage);
    void follow(const stagekit::ExitRecord& exit);
    std::string create();
    void receive(LoadEvent event);

    [[nodiscard]] Document& document() { return document_; }
    [[nodiscard]] Navigator& navigator() { return navigator_; }
    [[nodiscard]] Selection& selection() { return selection_; }
    [[nodiscard]] Handles& handles() { return handles_; }
    [[nodiscard]] ObjectTools& tools() { return tools_; }
    [[nodiscard]] const Scene& scene() const { return document_.scene(); }
    [[nodiscard]] const SceneView& view() const { return view_; }

private:
    void setScene(Scene scene);
    void setCustomStage(const StageBuilt& built);
    void addActor(const ActorData& actor);

    const ActorModels& actorModels_;
    Document document_;
    SceneView view_;
    Selection selection_;
    Navigator navigator_;
    Handles handles_;
    ObjectTools tools_;
    std::optional<Arrival> arriving_;
};

}  // namespace stageforge
