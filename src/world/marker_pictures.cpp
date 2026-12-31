#include "world/marker_pictures.hpp"

#include <utility>

#include "stagekit/utility/error.hpp"
#include "utility/hash.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr std::uint64_t kPainting = 1;
constexpr const char* kOwner = "markers";

}  // namespace

std::string MarkerPictures::fileOf(const std::string& owner) const {
    return shelf_.fileOf(Hash()
                             .add(kOwner)
                             .add(kPainting)
                             .add(place_->world->regions.version())
                             .add(place_->world->looks)
                             .add(owner)
                             .value());
}

std::optional<std::string> MarkerPictures::ready(const std::string& owner) {
    std::string file = fileOf(owner);
    return shelf_.state(file) == PictureShelf::State::Ready ? std::optional(std::move(file))
                                                            : std::nullopt;
}

std::optional<std::string> MarkerPictures::ofKind(const MarkerList& list, std::size_t kind) {
    const stagekit::MarkerKind& about = list.kind(kind);
    return about.hasPicture ? ready(about.id) : std::nullopt;
}

std::optional<std::string> MarkerPictures::ofMarker(const MarkerList& list, MarkerId marker) {
    const stagekit::WorldMarker& about = list.at(marker);
    return about.hasPicture ? ready(about.id) : std::nullopt;
}

void MarkerPictures::want(const MarkerList& list, const std::vector<MarkerId>& shown) {
    std::vector<PictureShelf::Wish> wishes;
    const auto wish = [&](const std::string& owner) {
        std::string file = fileOf(owner);
        if (shelf_.state(file) != PictureShelf::State::None) {
            return;
        }
        wishes.push_back({std::move(file), [owner](const stagekit::IWorlds& worlds) {
                              stagekit::Image out = worlds.markers()->picture(owner);
                              if (out.pixels.empty()) {
                                  stagekit::fail("{} has no picture", owner);
                              }
                              return out;
                          }});
    };
    for (const stagekit::MarkerKind& kind : list.kinds()) {
        if (kind.hasPicture) {
            wish(kind.id);
        }
    }
    for (const MarkerId marker : shown) {
        if (list.at(marker).hasPicture) {
            wish(list.at(marker).id);
        }
    }
    shelf_.want(kOwner, std::move(wishes));
}

}  // namespace stageforge
