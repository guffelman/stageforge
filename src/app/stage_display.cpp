#include "app/stage_display.hpp"

#include "utility/overloaded.hpp"

namespace stageforge {

void StageDisplay::show(const LoadEvent& event) {
    const Overloaded handler{
        [&](const Scene&) {
            viewport_.clear();
            viewport_.addActor(flameData());
            models_.clear();
        },
        [&](const PlaceOpened&) {
            viewport_.clear();
            viewport_.addRoom(0, {});
            models_.clear();
            sky_.reset();
        },
        [&](const StageBuilt& built) { showStage(built); },
        [&](const AddedBuilt& built) { showAdded(*built.added); },
        [&](const RoomData& room) {
            viewport_.addRoom(room.room, room.mesh);
            viewport_.addSolid(room.room, room.solid);
        },
        [&](const SkyData& sky) { viewport_.setSky(sky); },
        [&](const ActorData& actor) { viewport_.addActor(actor); },
        [&](const PictureRead& read) { viewport_.setPicture(read); },
        [&](const PlantsRead& read) { viewport_.addPlants(*read.block); },
        [&](const PlantsDropped& dropped) { viewport_.removePlants(dropped.region); },
        [&](const ModelDropped& dropped) { viewport_.removeActor(dropped.model); },
        [&](const PiecePicked& picked) { viewport_.addActor(picked.shown); },
        [&](const ModelBuilt& built) { showModel(built.model); },
        [](const auto&) {},
    };
    std::visit(handler, event);
}

void StageDisplay::showStage(const StageBuilt& built) {
    if (built.scene) {
        viewport_.clear();
        viewport_.addActor(flameData());
        viewport_.addRoom(0, {});
        models_.clear();
        sky_.reset();
    }
    showSky(built.preview->sky);
    viewport_.addSolid(0, built.preview->solid);
    for (const auto& [key, model] : built.preview->models) {
        showModel(model);
    }
}

void StageDisplay::showAdded(const AddedPreview& added) {
    viewport_.clearAddedSolids();
    for (const auto& [room, solid] : added.solids) {
        viewport_.addAddedSolid(room, solid);
    }
    for (const auto& [key, model] : added.models) {
        showModel(model);
    }
}

void StageDisplay::showSky(const std::shared_ptr<const SkyData>& sky) {
    if (sky == sky_) {
        return;
    }
    sky_ = sky;
    if (sky_ != nullptr) {
        viewport_.setSky(*sky_);
    } else {
        viewport_.clearSky();
    }
}

void StageDisplay::showModel(const std::shared_ptr<const ModelPreview>& model) {
    auto& shown = models_[model->data.key];
    if (shown != model) {
        shown = model;
        viewport_.addActor(model->data);
    }
}

}  // namespace stageforge
