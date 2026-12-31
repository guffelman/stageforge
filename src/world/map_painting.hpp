#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_set>
#include <vector>

#include "assets/sketch.hpp"
#include "world/lost_assets.hpp"
#include "world/map_edits.hpp"
#include "world/map_pictures.hpp"
#include "world/map_plants.hpp"
#include "world/map_view.hpp"
#include "world/model_pool.hpp"
#include "world/region_extents.hpp"

namespace stageforge {

using MapClock = std::chrono::steady_clock;

struct MapSupplies {
    std::shared_ptr<const OpenPlace> place;
    std::shared_ptr<RegionExtents> extents;
    std::shared_ptr<ModelPool> models;
    std::shared_ptr<MapPictures> pictures;
    std::shared_ptr<MapPlants> plants;
    std::shared_ptr<LostAssets> lost = std::make_shared<LostAssets>();
};

class MapPainting {
public:
    MapPainting(MapSupplies supplies, const MapLens& lens, std::shared_ptr<const MapCast> far,
                TileEdits edits);

    [[nodiscard]] bool work(const stagekit::IWorlds& worlds, MapClock::time_point until);
    [[nodiscard]] stagekit::Image finish() { return sketch_.finish(); }
    [[nodiscard]] bool isPartial() const { return isPartial_; }
    [[nodiscard]] bool showsWater() const { return sketch_.showsWater(); }

private:
    struct Share {
        std::uint32_t first = 0;
        std::uint32_t count = 0;
    };
    struct Drawable {
        Share share;
        std::shared_ptr<const SketchModel> model;
        PictureLevels pictures;
        bool isPartial = false;
    };

    void readNext(const stagekit::IWorlds& worlds);
    void choose();
    [[nodiscard]] std::span<const MapThing* const> thingsOf(const Share& share) const {
        return std::span(chosen_).subspan(share.first, share.count);
    }
    [[nodiscard]] Share takeQuickest();
    [[nodiscard]] Drawable read(const stagekit::IWorlds& worlds, const Share& share) const;
    void drawNext(const stagekit::IWorlds& worlds);
    void draw(const Drawable& drawable);
    void addPictures(const stagekit::IWorlds& worlds, std::span<const MapThing* const> things,
                     Drawable& out) const;
    [[nodiscard]] bool isPassing(const std::string& asset, bool isRead) const;
    void endRound();
    [[nodiscard]] std::size_t quickest() const;
    [[nodiscard]] bool isNeeded(const std::optional<stagekit::Bounds>& extent) const;
    [[nodiscard]] float roomIn(const stagekit::Bounds& box) const;
    [[nodiscard]] bool isFull(const stagekit::Bounds& box) const;
    [[nodiscard]] stagekit::Bounds inScene(const stagekit::Bounds& box) const;
    [[nodiscard]] bool isShown(const MapThing& thing, float distance) const;

    MapSupplies supplies_;
    MapLens lens_;
    std::shared_ptr<const MapCast> far_;
    TileEdits edits_;
    Sketch sketch_;
    MapCast near_;
    std::vector<MapRound> rounds_;
    std::size_t round_ = 0;
    std::size_t region_ = 0;
    bool isChosen_ = false;
    bool isPartial_ = false;
    std::vector<const MapThing*> chosen_;
    std::vector<Share> left_;
    std::unordered_set<std::uint64_t> done_;
};

class MapCasting {
public:
    MapCasting(const OpenPlace& place, const MapLens& lens);

    [[nodiscard]] bool work(const stagekit::IWorlds& worlds, const OpenPlace& place,
                            RegionExtents& extents, MapClock::time_point until);
    [[nodiscard]] std::shared_ptr<const MapCast> cast() const { return cast_; }
    [[nodiscard]] const MapLens& lens() const { return lens_; }

private:
    MapLens lens_;
    std::shared_ptr<MapCast> cast_ = std::make_shared<MapCast>();
    std::vector<RegionId> regions_;
    std::size_t next_ = 0;
};

}  // namespace stageforge
