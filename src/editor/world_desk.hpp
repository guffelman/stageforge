#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "editor/document.hpp"
#include "editor/object_seeker.hpp"
#include "editor/travel.hpp"
#include "world/area_tree.hpp"
#include "world/asset_pictures.hpp"
#include "world/layer_stream.hpp"
#include "world/link_finder.hpp"
#include "world/map_layers.hpp"
#include "world/map_space.hpp"
#include "world/marker_book.hpp"
#include "world/marker_details.hpp"
#include "world/marker_pictures.hpp"
#include "world/outline.hpp"
#include "world/picture_shelf.hpp"
#include "world/spot_book.hpp"
#include "world/usage_index.hpp"
#include "world/use_finder.hpp"
#include "world/world_catalogue.hpp"
#include "world/world_map.hpp"

namespace stageforge {

class WorldDesk {
public:
    WorldDesk(IErrands& errands, WorldObjects& objects, Navigator& navigator, Selection& selection)
        : world_(objects.stream()),
          navigator_(navigator),
          travel_(world_, navigator),
          seeker_(objects, selection),
          catalogue_(errands),
          shelf_(errands),
          map_(errands, shelf_),
          pictures_(shelf_, catalogue_),
          layers_(errands),
          links_(errands),
          mapLayers_(errands, layers_),
          markers_(errands),
          markerPictures_(shelf_),
          markerDetails_(errands),
          usage_(errands),
          uses_(errands, usage_),
          outline_(errands, world_, catalogue_) {}

    void setFolder(std::filesystem::path folder, std::size_t limit);
    void openSpace(std::filesystem::path file);
    void chooseSpace(unsigned gigabytes);
    void open(const std::shared_ptr<const OpenPlace>& place);
    void close();
    [[nodiscard]] bool update();
    void follow(const Document& document);
    void goToObject(ObjectSeeker::Sought sought, const std::string& title,
                    const stagekit::Vec3& position, float size);
    void goToMarker(MarkerId marker);
    void goToShape(const LayerRef& shape);
    void goToArea(AreaId area);

    [[nodiscard]] Travel& travel() { return travel_; }
    [[nodiscard]] SpotBook& spots() { return spots_; }
    [[nodiscard]] AreaTree& areas() { return areas_; }
    [[nodiscard]] WorldCatalogue& catalogue() { return catalogue_; }
    [[nodiscard]] const WorldCatalogue& catalogue() const { return catalogue_; }
    [[nodiscard]] PictureShelf& shelf() { return shelf_; }
    [[nodiscard]] const MapSpace& space() const { return space_; }
    [[nodiscard]] WorldMap& map() { return map_; }
    [[nodiscard]] AssetPictures& pictures() { return pictures_; }
    [[nodiscard]] LayerStream& layers() { return layers_; }
    [[nodiscard]] const LinkFinder& links() const { return links_; }
    [[nodiscard]] MapLayers& mapLayers() { return mapLayers_; }
    [[nodiscard]] const UsageIndex& usage() const { return usage_; }
    [[nodiscard]] MarkerBook& markers() { return markers_; }
    [[nodiscard]] const MarkerBook& markers() const { return markers_; }
    [[nodiscard]] MarkerPictures& markerPictures() { return markerPictures_; }
    [[nodiscard]] MarkerDetails& markerDetails() { return markerDetails_; }
    [[nodiscard]] UseFinder& uses() { return uses_; }
    [[nodiscard]] const UseFinder& uses() const { return uses_; }
    [[nodiscard]] Outline& outline() { return outline_; }
    [[nodiscard]] const Outline& outline() const { return outline_; }

private:
    void wantMarkerPictures();

    WorldStream& world_;
    Navigator& navigator_;
    std::filesystem::path folder_;
    std::size_t fittingSpace_ = 0;
    MapSpace space_;
    std::shared_ptr<const OpenPlace> place_;
    std::optional<unsigned> followed_;
    Travel travel_;
    ObjectSeeker seeker_;
    SpotBook spots_;
    AreaTree areas_;
    WorldCatalogue catalogue_;
    PictureShelf shelf_;
    WorldMap map_;
    AssetPictures pictures_;
    LayerStream layers_;
    LinkFinder links_;
    MapLayers mapLayers_;
    MarkerBook markers_;
    MarkerPictures markerPictures_;
    MarkerDetails markerDetails_;
    std::optional<std::pair<unsigned, unsigned>> picturedFor_;
    UsageIndex usage_;
    UseFinder uses_;
    Outline outline_;
};

}  // namespace stageforge
