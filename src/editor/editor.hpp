#pragma once

#include <array>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "courage/level/project.hpp"
#include "editor/barrier_tool.hpp"
#include "editor/cast_preview.hpp"
#include "editor/catalogue.hpp"
#include "editor/change_list.hpp"
#include "editor/connections.hpp"
#include "editor/cutscene_preview.hpp"
#include "editor/document.hpp"
#include "editor/effect_player.hpp"
#include "editor/handles.hpp"
#include "editor/land_tool.hpp"
#include "editor/landscaper.hpp"
#include "editor/move_preview.hpp"
#include "editor/move_table.hpp"
#include "editor/navigator.hpp"
#include "editor/object_tools.hpp"
#include "editor/paint_tool.hpp"
#include "editor/picker.hpp"
#include "editor/piece_shelf.hpp"
#include "editor/piece_tool.hpp"
#include "editor/plugin_tools.hpp"
#include "editor/point_tool.hpp"
#include "editor/scene_painter.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "editor/world_desk.hpp"
#include "editor/world_objects.hpp"
#include "project/project_views.hpp"
#include "scene/level.hpp"
#include "scene/view_quality.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

struct ShownMarks {
    unsigned scene = 0;
    unsigned view = 0;
    unsigned layers = 0;
    std::set<ObjectId> selected;
    float hour = 0;
    std::vector<Instance> handles;
    bool operator==(const ShownMarks&) const = default;
};

enum class Mode { Edit, Pieces, Land, Barrier, Point, Paint };
inline constexpr std::array<std::string_view, 6> kModeNames{"edit",    "pieces", "land",
                                                            "barrier", "point",  "paint"};
[[nodiscard]] inline Mode readMode(std::string_view name) {
    return stagekit::fromName<Mode>(kModeNames, "mode", name);
}
[[nodiscard]] constexpr std::string_view nameOf(Mode value) {
    return kModeNames[static_cast<std::size_t>(value)];
}

class Editor {
public:
    Editor(Loader& loader, const ActorModels& actorModels, const stagekit::IGame& game,
           level::Project projects, PiecePaths pieces, std::filesystem::path previews,
           Animations::Play play);
    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void useGame(const stagekit::IGame& game);
    void lookAround();
    void showMissing(bool on) { view_.showMissing(on); }
    void setSight(float sight) { view_.setSight(sight); }
    void setWeather(std::size_t weather) { view_.setWeather(weather); }
    void setQuality(const QualityStep& step);
    void useModFiles();
    void showBaked(bool on) { view_.showBaked(on); }
    void show(ObjectId id, const std::shared_ptr<const stagekit::LivePose>& pose);
    void playClip(const GameFile& clip);
    void openModel(const GameFile& file);
    void closeModel();
    void stopPose(ObjectId id) { view_.stopPose(id); }
    void clearPoses() { view_.clearPoses(); }
    void setFlags(std::optional<stagekit::LiveFlags> flags) { view_.setFlags(std::move(flags)); }
    void hide(std::set<ObjectId> objects) { view_.hide(std::move(objects)); }
    void openProject(level::Project projects);
    [[nodiscard]] bool openLast();
    [[nodiscard]] bool openAgain();
    void useDisc(const std::filesystem::path& disc, Loader::DiscUsed used) {
        loader_.useDisc(disc, std::move(used));
    }
    [[nodiscard]] bool hasDisc() const { return loader_.hasGame(); }
    [[nodiscard]] unsigned openings() const { return loader_.openings(); }
    void keepView();
    [[nodiscard]] StartPoint startPoint() const;
    [[nodiscard]] StartPoint inFrontOf(const Object& object) const;
    void open(const std::string& stage);
    void listOwnStages();
    void follow(const stagekit::ExitRecord& exit);
    std::string create(const std::string& title = {});
    void receive(LoadEvent event);
    void setMode(Mode mode);

    [[nodiscard]] ProjectViews& views() { return views_; }
    [[nodiscard]] Document& document() { return document_; }
    [[nodiscard]] const Document& document() const { return document_; }
    [[nodiscard]] Navigator& navigator() { return navigator_; }
    [[nodiscard]] CutscenePreview& preview() { return preview_; }
    [[nodiscard]] MoveTable& moves() { return moves_; }
    [[nodiscard]] MovePreview& movePreview() { return movePreview_; }
    [[nodiscard]] EffectPlayer& effects() { return effects_; }
    [[nodiscard]] Selection& selection() { return selection_; }
    [[nodiscard]] const Selection& selection() const { return selection_; }
    [[nodiscard]] Handles& handles() { return handles_; }
    [[nodiscard]] ObjectTools& tools() { return tools_; }
    [[nodiscard]] PieceTool& pieceTool() { return pieceTool_; }
    [[nodiscard]] LandTool& landTool() { return landTool_; }
    [[nodiscard]] PaintTool& paintTool() { return paintTool_; }
    [[nodiscard]] BarrierTool& barrierTool() { return barrierTool_; }
    [[nodiscard]] const PointTool& pointTool() const { return pointTool_; }
    [[nodiscard]] Landscaper& landscaper() { return landscaper_; }
    [[nodiscard]] PluginTools& pluginTools() { return pluginTools_; }
    [[nodiscard]] PieceShelf& shelf() { return shelf_; }
    [[nodiscard]] const Catalogue& catalogue() const { return catalogue_; }
    [[nodiscard]] WorldObjects& objects() { return objects_; }
    [[nodiscard]] const WorldObjects& objects() const { return objects_; }
    [[nodiscard]] WorldStream& world() { return world_; }
    [[nodiscard]] const WorldStream& world() const { return world_; }
    [[nodiscard]] WorldDesk& desk() { return desk_; }
    [[nodiscard]] const WorldDesk& desk() const { return desk_; }
    [[nodiscard]] const ChangeList& changes();
    [[nodiscard]] Mode mode() const { return mode_; }
    [[nodiscard]] bool canPick() const {
        return document_.isOpen() && !document_.isCustom() && document_.place() == nullptr;
    }
    [[nodiscard]] IPointerTool& pointerTool();
    [[nodiscard]] ShownMarks shown();
    [[nodiscard]] const Scene& scene() const { return document_.scene(); }
    [[nodiscard]] const SceneView& view() const { return view_; }
    [[nodiscard]] const ActorModel* modelOf(const Object& object) const {
        return actorModels_.find(object);
    }
    [[nodiscard]] const ScenePainter& painter() const { return painter_; }
    [[nodiscard]] const std::vector<SwitchLink>& connections() { return connections_.links(); }

private:
    [[nodiscard]] StageView stageView() const;
    void setScene(Scene scene, std::shared_ptr<const OpenPlace> place = nullptr);
    void setCustomStage(const StageBuilt& built);
    void addActor(const ActorData& actor);
    void showModel(const ActorData& model);
    void finishTool();
    void stopPaint();
    void lookAroundWorld();

    Loader& loader_;
    const ActorModels& actorModels_;
    Document document_;
    ProjectViews views_;
    WorldStream world_;
    float lines_ = stepOf(kUsualQuality).lines;
    WorldObjects objects_;
    SceneView view_;
    Picker picker_;
    ScenePainter painter_;
    Connections connections_;
    Selection selection_;
    Navigator navigator_;
    WorldDesk desk_;
    CastPreview cast_{document_.scene(), view_, actorModels_, document_.animations()};
    CutscenePreview preview_{navigator_, cast_};
    MoveTable moves_{document_, loader_};
    MovePreview movePreview_{moves_, view_};
    EffectPlayer effects_{document_.scene(), view_, document_.effects()};
    Handles handles_;
    ObjectTools tools_;
    PieceShelf shelf_;
    PieceTool pieceTool_;
    LandTool landTool_;
    PaintTool paintTool_;
    BarrierTool barrierTool_{document_, view_, picker_};
    PointTool pointTool_{document_.scene(), view_, picker_};
    Landscaper landscaper_{loader_, document_, shelf_};
    PluginTools pluginTools_{document_, selection_};
    Catalogue catalogue_;
    ChangeList changes_;
    Mode mode_ = Mode::Edit;
    std::optional<level::Arrival> arriving_;
    StageView beforeModel_;
    std::set<ObjectId> held_;
};

}  // namespace stageforge
