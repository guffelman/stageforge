#include "editor/editor.hpp"

#include <utility>

#include "utility/overloaded.hpp"

namespace stageforge {

Editor::Editor(Loader& loader, const ActorModels& actorModels, Projects projects,
               Animations::Play play)
    : actorModels_(actorModels),
      document_(loader, std::move(projects), std::move(play)),
      view_(document_.scene(), actorModels),
      selection_(document_.scene(), actorModels),
      navigator_(document_.scene(), view_, selection_),
      handles_(document_, view_, selection_, navigator_.camera()),
      tools_(document_, view_, selection_, navigator_.camera()) {}

void Editor::open(const std::string& stage) {
    arriving_.reset();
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
        [](StageList&) {},
        [](ActorList&) {},
        [](ArrivalList&) {},
        [](SkyData&) {},
        [](StageFinished&) {},
        [](LoadFailed&) {},
    };
    std::visit(handler, event);
}

void Editor::setScene(Scene scene) {
    selection_.clear();
    handles_.reset();
    document_.setScene(std::move(scene));
    view_.reset();
    document_.loadChanges();
    if (arriving_ && !document_.scene().stage().empty()) {
        navigator_.goToArrival(*std::exchange(arriving_, std::nullopt));
    } else {
        navigator_.goToStart();
    }
}

void Editor::setCustomStage(const StageBuilt& built) {
    if (built.scene) {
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
