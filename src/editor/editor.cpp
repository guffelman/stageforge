#include "editor/editor.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "utility/overloaded.hpp"

namespace stageforge {

Editor::Editor(Loader& loader, const ActorModels& actorModels, Projects projects, PiecePaths pieces,
               Animations::Play play)
    : actorModels_(actorModels),
      document_(loader, std::move(projects), std::move(play)),
      view_(document_.scene(), actorModels),
      picker_(document_.scene(), view_),
      painter_(document_.scene(), view_),
      selection_(document_.scene(), actorModels),
      navigator_(document_.scene(), view_, picker_, selection_),
      handles_(document_, view_, picker_, selection_, navigator_.camera()),
      tools_(document_, view_, picker_, selection_, navigator_.camera()),
      shelf_(loader, document_, std::move(pieces)),
      pieceTool_(loader, document_, view_, shelf_),
      landTool_(loader, document_) {}

Mode readMode(std::string_view name) {
    const auto found = std::ranges::find(kModeNames, name);
    if (found == kModeNames.end()) {
        stagekit::fail("there is no mode called {}", name);
    }
    return static_cast<Mode>(found - kModeNames.begin());
}

IPointerTool& Editor::pointerTool() {
    switch (mode_) {
        case Mode::Pieces: return pieceTool_;
        case Mode::Land: return landTool_;
        case Mode::Edit: break;
    }
    return handles_;
}

void Editor::setMode(Mode mode) {
    if (mode == mode_) {
        return;
    }
    pointerTool().reset();
    selection_.clear();
    mode_ = mode;
}

void Editor::open(const std::string& stage) {
    arriving_.reset();
    pointerTool().reset();
    document_.open(stage);
    setScene({});
}

void Editor::follow(const stagekit::ExitRecord& exit) {
    const Arrival arrival{exit.room, exit.spawn};
    if (exit.stage == scene().stage()) {
        navigator_.goToArrival(arrival);
        return;
    }
    open(exit.stage);
    arriving_ = arrival;
}

std::string Editor::create() {
    const std::string name = document_.projects().create();
    open(name);
    return name;
}

void Editor::receive(LoadEvent event) {
    const Overloaded handler{
        [&](Scene& scene) { setScene(std::move(scene)); },
        [&](StageBuilt& built) { setCustomStage(built); },
        [&](RoomData& room) { view_.addRoom(std::move(room)); },
        [&](ActorData& actor) { addActor(actor); },
        [&](ClipList& list) { document_.animations().setClipList(list); },
        [&](ClipLoaded& clip) { document_.animations().setClip(clip); },
        [&](ClipImported& clip) { document_.animations().useFile(clip); },
        [&](PiecePicked& picked) { pieceTool_.show(picked); },
        [&](PieceMade& piece) { tools_.addPiece(piece); },
        [&](ModelBuilt& built) { view_.addModel(built.model); },
        [&](PieceDrawn&) { shelf_.noteDrawn(); },
        [&](StageList&) { shelf_.drawMissing(); },
        [](ActorList&) {},
        [](ArrivalList&) {},
        [](SkyData&) {},
        [&](SkyTaken& sky) { tools_.setLight(std::move(sky.light)); },
        [&](StageFinished&) { shelf_.drawMissing(); },
        [](LoadFailed&) {},
    };
    std::visit(handler, event);
}

void Editor::setScene(Scene scene) {
    selection_.clear();
    pointerTool().reset();
    document_.setScene(std::move(scene));
    view_.reset();
    document_.loadChanges();
    if (arriving_ && document_.isOpen()) {
        navigator_.goToArrival(*std::exchange(arriving_, std::nullopt));
    } else {
        navigator_.goToStart();
    }
}

void Editor::setCustomStage(const StageBuilt& built) {
    if (built.scene) {
        setMode(Mode::Edit);
        setScene(*built.scene);
    }
    document_.setCustomStage(built);
    view_.setCustomStage(*built.stage);
}

void Editor::addActor(const ActorData& actor) {
    view_.addActor(actor);
    if (const ActorModel* model = actorModels_.byKey(actor.key)) {
        document_.animations().addActor(*model, actor);
    }
}

}  // namespace stageforge
