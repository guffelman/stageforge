#pragma once

#include <array>
#include <string>
#include <string_view>

#include "editor/document.hpp"
#include "editor/handles.hpp"
#include "editor/land_tool.hpp"
#include "editor/navigator.hpp"
#include "editor/object_tools.hpp"
#include "editor/picker.hpp"
#include "editor/piece_shelf.hpp"
#include "editor/piece_tool.hpp"
#include "editor/projects.hpp"
#include "editor/scene_painter.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "utility/names.hpp"

namespace stageforge {

enum class Mode { Edit, Pieces, Land };
inline constexpr std::array<std::string_view, 3> kModeNames{"edit", "pieces", "land"};
[[nodiscard]] inline Mode readMode(std::string_view name) {
    return fromName<Mode>(kModeNames, "mode", name);
}
[[nodiscard]] constexpr std::string_view nameOf(Mode value) {
    return kModeNames[static_cast<std::size_t>(value)];
}

class Editor {
public:
    Editor(Loader& loader, const ActorModels& actorModels, Projects projects, PiecePaths pieces,
           Animations::Play play);
    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void open(const std::string& stage);
    void follow(const stagekit::ExitRecord& exit);
    std::string create();
    void receive(LoadEvent event);
    void setMode(Mode mode);

    [[nodiscard]] Document& document() { return document_; }
    [[nodiscard]] Navigator& navigator() { return navigator_; }
    [[nodiscard]] Selection& selection() { return selection_; }
    [[nodiscard]] Handles& handles() { return handles_; }
    [[nodiscard]] ObjectTools& tools() { return tools_; }
    [[nodiscard]] PieceTool& pieceTool() { return pieceTool_; }
    [[nodiscard]] LandTool& landTool() { return landTool_; }
    [[nodiscard]] PieceShelf& shelf() { return shelf_; }
    [[nodiscard]] Mode mode() const { return mode_; }
    [[nodiscard]] bool canPick() const { return document_.isOpen() && !document_.isCustom(); }
    [[nodiscard]] IPointerTool& pointerTool();
    [[nodiscard]] const Scene& scene() const { return document_.scene(); }
    [[nodiscard]] const SceneView& view() const { return view_; }
    [[nodiscard]] const ScenePainter& painter() const { return painter_; }

private:
    void setScene(Scene scene);
    void setCustomStage(const StageBuilt& built);
    void addActor(const ActorData& actor);

    const ActorModels& actorModels_;
    Document document_;
    SceneView view_;
    Picker picker_;
    ScenePainter painter_;
    Selection selection_;
    Navigator navigator_;
    Handles handles_;
    ObjectTools tools_;
    PieceShelf shelf_;
    PieceTool pieceTool_;
    LandTool landTool_;
    Mode mode_ = Mode::Edit;
    std::optional<Arrival> arriving_;
};

}  // namespace stageforge
