#include "world/asset_pictures.hpp"

#include <bit>
#include <utility>

#include "assets/prop_mesh.hpp"
#include "assets/sketch.hpp"
#include "stagekit/utility/error.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

constexpr SketchSize kSize{320, 220};
constexpr std::uint64_t kPainting = 6;
constexpr const char* kOwner = "assets";

}  // namespace

stagekit::Image paintAsset(const stagekit::IWorlds& worlds, const std::string& model) {
    const SketchModel data(propData(model, worlds.model(model, {})));
    if (data.bounds().empty()) {
        stagekit::fail("{} has nothing to draw", model);
    }
    Sketch sketch(kSize, viewFromFront(data.bounds(), kSize));
    sketch.draw(data, {});
    return sketch.finish();
}

std::string AssetPictures::fileOf(EntryId entry) const {
    const AssetIndex::Entry about = catalogue_.index()->at(entry);
    Hash hash;
    hash.add(kPainting).add(about.id);
    for (const float size : {about.size.x, about.size.y, about.size.z}) {
        hash.add(std::bit_cast<std::uint32_t>(size));
    }
    return shelf_.fileOf(hash.value());
}

void AssetPictures::look(const std::vector<EntryId>& nearestFirst) {
    std::vector<PictureShelf::Wish> wishes;
    for (const EntryId entry : nearestFirst) {
        const AssetIndex::Entry about = catalogue_.index()->at(entry);
        if (!about.readable) {
            continue;
        }
        std::string file = fileOf(entry);
        if (shelf_.state(file) == PictureShelf::State::None) {
            wishes.push_back(
                {std::move(file), [model = std::string(about.id)](const stagekit::IWorlds& worlds) {
                     return paintAsset(worlds, model);
                 }});
        }
    }
    shelf_.want(kOwner, std::move(wishes));
}

}  // namespace stageforge
