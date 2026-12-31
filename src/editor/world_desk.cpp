#include "editor/world_desk.hpp"

#include <format>
#include <utility>

#include "scene/place_edits.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr float kMarkerSize = 12;

}  // namespace

void WorldDesk::setFolder(std::filesystem::path folder, std::size_t limit) {
    folder_ = std::move(folder);
    fittingSpace_ = limit;
    shelf_.setFolder(folder_, space_.bytes(fittingSpace_));
}

void WorldDesk::openSpace(std::filesystem::path file) {
    space_.open(std::move(file));
    shelf_.setFolder(folder_, space_.bytes(fittingSpace_));
}

void WorldDesk::chooseSpace(unsigned gigabytes) {
    space_.choose(gigabytes);
    shelf_.setLimit(space_.bytes(fittingSpace_));
}

void WorldDesk::open(const std::shared_ptr<const OpenPlace>& place) {
    const WorldInfo& info = *place->world;
    place_ = place;
    travel_.reset();
    spots_.open(info.spots);
    areas_.open(place);
    catalogue_.open(info.kinds);
    shelf_.open(place->name.game);
    map_.open(place);
    layers_.open(place);
    links_.open(place);
    markers_.open(place);
    markerPictures_.open(place);
    usage_.open(place, folder_ / place->name.game /
                           std::format("uses-{:016x}.bin", info.regions.version()));
    uses_.open(place);
}

void WorldDesk::close() {
    place_.reset();
    followed_.reset();
    travel_.reset();
    seeker_.cancel();
    spots_.close();
    areas_.close();
    catalogue_.close();
    map_.close();
    shelf_.close();
    mapLayers_.close();
    layers_.close();
    links_.close();
    markers_.close();
    markerPictures_.close();
    markerDetails_.close();
    picturedFor_.reset();
    uses_.close();
    usage_.close();
    outline_.close();
}

bool WorldDesk::update() {
    const bool moved = travel_.update();
    layers_.look(navigator_.camera().eye());
    links_.follow(layers_);
    map_.update();
    mapLayers_.update();
    wantMarkerPictures();
    areas_.follow(markers_.list());
    const auto& chosen = markers_.selected();
    markerDetails_.show(chosen ? &markers_.list()->at(*chosen).id : nullptr);
    uses_.update();
    seeker_.update(travel_);
    return moved;
}

void WorldDesk::follow(const Document& document) {
    const auto& models = catalogue_.index();
    if (place_ == nullptr || models == nullptr || document.previewing() ||
        followed_ == document.revision()) {
        return;
    }
    followed_ = document.revision();
    map_.setEdits(mapEditsFrom(editsBetween(document.original(), document.scene(), *place_),
                               originalsOf(document.original(), document.scene()), *models,
                               *place_));
}

void WorldDesk::goToObject(ObjectSeeker::Sought sought, const std::string& title,
                           const stagekit::Vec3& position, float size) {
    travel_.goToThing(title, position, size);
    seeker_.seek(std::move(sought));
}

void WorldDesk::wantMarkerPictures() {
    const std::pair now(markers_.mapRevision(), shelf_.evictions());
    if (markers_.list() == nullptr || picturedFor_ == now) {
        return;
    }
    picturedFor_ = now;
    std::vector<MarkerId> shown;
    for (const MarkerGroup& group : markers_.onMap()) {
        shown.push_back(group.marker);
    }
    markerPictures_.want(*markers_.list(), shown);
}

void WorldDesk::goToMarker(MarkerId marker) {
    const stagekit::WorldMarker& about = markers_.list()->at(marker);
    travel_.goToThing(about.title, about.position, kMarkerSize);
    markers_.select(marker);
}

void WorldDesk::goToArea(AreaId area) {
    const AreaBook::Area& about = place_->world->areas.at(area);
    travel_.goToArea(about.about.title, about.about.position, about.size);
    areas_.select(area);
}

void WorldDesk::goToShape(const LayerRef& ref) {
    const stagekit::LayerShape* shape = layers_.find(ref);
    if (const LinkFinder::Linked* linked = links_.find(ref.shape);
        shape == nullptr && linked != nullptr && linked->layer == ref.layer) {
        shape = &linked->shape;
    }
    if (shape != nullptr) {
        stagekit::Bounds bounds;
        for (const stagekit::Vec3& point : shape->points) {
            bounds.add(point);
        }
        travel_.goToThing(shape->title, bounds.center(), stagekit::length(bounds.size()));
        layers_.turn(ref.layer, true);
        layers_.select(ref);
    }
}

}  // namespace stageforge
