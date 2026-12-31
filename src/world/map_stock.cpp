#include "world/map_stock.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <format>
#include <string_view>
#include <system_error>
#include <utility>

#include "stagekit/formats/image.hpp"
#include "world/map_water.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;
using stagekit::Color;
using stagekit::Image;

constexpr double kPixelBytes = 2.4;
constexpr std::string_view kJoined = "-joined";
constexpr double kDiskShare = 0.85;
constexpr int kLeastGap = 2;

float middleOf(unsigned at, unsigned level) {
    return (static_cast<float>(at) + 0.5F) / static_cast<float>(1U << level);
}

float gapBetween(const MapTile& a, const MapTile& b) {
    return std::hypot(middleOf(a.x, a.level) - middleOf(b.x, b.level),
                      middleOf(a.y, a.level) - middleOf(b.y, b.level));
}

std::optional<fs::path> fileIn(const SurveyWish& wish, const MapTile& tile, bool isJoined) {
    const std::string name = MapStock::nameOf(tile, isJoined) + ".png";
    for (const fs::path& folder : {wish.land, wish.water}) {
        std::error_code problem;
        if (fs::is_regular_file(folder / name, problem)) {
            return folder / name;
        }
    }
    return std::nullopt;
}

class SeaColor {
public:
    explicit SeaColor(const SurveyWish& wish)
        : square_(seaSquare(wish.square)),
          picture_(wish.hasSea ? Image::read(wish.water / "sea.png") : Image(1, 1, {0, 0, 0, 0})) {}

    [[nodiscard]] bool isShown(const Color& pixel, float x, float z) const {
        if (pixel[3] == 0) {
            return true;
        }
        const Color& sea = picture_.at(at((x - square_.x) / square_.size, picture_.width),
                                       at((z - square_.z) / square_.size, picture_.height));
        for (std::size_t channel = 0; channel < pixel.size(); ++channel) {
            if (std::abs(int{pixel[channel]} - int{sea[channel]}) > kLeastGap) {
                return false;
            }
        }
        return true;
    }

private:
    static int at(float share, int size) {
        return std::clamp(static_cast<int>(share * static_cast<float>(size)), 0, size - 1);
    }

    MapSquare square_;
    Image picture_;
};

void survey(const MapTile& tile, const Image& picture, const SurveyWish& wish, const SeaColor& sea,
            MapLand& land) {
    const MapSquare square = squareOf(wish.square, tile);
    const unsigned finer = land.level() - tile.level;
    const float step = square.size / static_cast<float>(picture.width);
    for (int y = 0; y < picture.height; ++y) {
        for (int x = 0; x < picture.width; ++x) {
            if (sea.isShown(picture.at(x, y), square.x + (static_cast<float>(x) + 0.5F) * step,
                            square.z + (static_cast<float>(y) + 0.5F) * step)) {
                continue;
            }
            const auto part = [&](unsigned from, int pixel) {
                return (from << finer) + ((static_cast<unsigned>(pixel) << finer) /
                                          static_cast<unsigned>(picture.width));
            };
            land.add({land.level(), part(tile.x, x), part(tile.y, y)});
        }
    }
}

}  // namespace

MapLand::MapLand(unsigned level) {
    levels_.clear();
    for (unsigned at = 0; at <= level; ++at) {
        levels_.emplace_back(std::size_t{1} << (2 * at), false);
    }
}

void MapLand::add(const MapTile& tile) {
    for (MapTile at = tile;; at = at.up()) {
        auto spot = levels_[at.level][(std::size_t{at.y} << at.level) + at.x];
        if (spot) {
            return;
        }
        spot = true;
        if (at.level == 0) {
            return;
        }
    }
}

bool MapLand::has(const MapTile& tile) const {
    return tile.level < levels_.size() &&
           levels_[tile.level][(std::size_t{tile.y} << tile.level) + tile.x];
}

std::size_t MapLand::count(unsigned level) const {
    return static_cast<std::size_t>(std::ranges::count(levels_[level], true));
}

std::vector<MapTile> MapLand::tiles(unsigned level) const {
    std::vector<MapTile> out;
    for (unsigned y = 0; y < 1U << level; ++y) {
        for (unsigned x = 0; x < 1U << level; ++x) {
            if (const MapTile tile{level, x, y}; has(tile)) {
                out.push_back(tile);
            }
        }
    }
    return out;
}

unsigned stockLevel(const MapSquare& square, unsigned base, unsigned last) {
    unsigned level = base;
    while (level < last &&
           static_cast<float>(kTilePixels) / squareOf(square, {level + 1, 0, 0}).size <=
               kStockPixels) {
        ++level;
    }
    return level;
}

MapSurvey surveyOf(const SurveyWish& wish) {
    MapSurvey out;
    out.land = MapLand(stockLevel(wish.square, wish.base, wish.last));
    const SeaColor sea(wish);
    for (unsigned y = 0; y < 1U << wish.base; ++y) {
        for (unsigned x = 0; x < 1U << wish.base; ++x) {
            const MapTile tile{wish.base, x, y};
            if (const auto file = fileIn(wish, tile, false)) {
                survey(tile, Image::read(*file), wish, sea, out.land);
            }
        }
    }
    const auto bytes = [&] {
        std::size_t squares = 0;
        for (unsigned level = 0; level <= out.land.level(); ++level) {
            squares += out.land.count(level);
        }
        return static_cast<double>(squares * kTilePixels * kTilePixels) * kPixelBytes;
    };
    while (out.land.level() > wish.base && bytes() > kDiskShare * static_cast<double>(wish.disk)) {
        out.land.cutTo(out.land.level() - 1);
    }
    for (unsigned level = 0; level <= out.land.level(); ++level) {
        for (const MapTile& tile : out.land.tiles(level)) {
            if (fileIn(wish, tile, level < out.land.level())) {
                out.done.insert(tile);
            }
        }
    }
    return out;
}

std::vector<std::string> dropOthers(const fs::path& folder, unsigned base, unsigned level) {
    std::vector<std::string> dropped;
    std::error_code problem;
    for (fs::directory_iterator at(folder, problem), end; at != end && !problem;
         at.increment(problem)) {
        const std::string name = at->path().stem().string();
        unsigned found = 0;
        const auto read = std::from_chars(name.data(), name.data() + name.size(), found);
        const bool isTile = read.ec == std::errc() && at->path().extension() == ".png";
        if (isTile && found > base &&
            (found > level || name.ends_with(kJoined) != (found < level))) {
            std::error_code gone;
            if (fs::remove(at->path(), gone)) {
                dropped.push_back(name);
            }
        }
    }
    return dropped;
}

std::string MapStock::nameOf(const MapTile& tile, bool isJoined) {
    return std::format("{}-{}-{}{}", tile.level, tile.x, tile.y, isJoined ? kJoined : "");
}

void MapStock::open(MapSurvey survey) {
    land_ = std::move(survey.land);
    done_ = std::move(survey.done);
    isOpen_ = true;
    left_ = land_.tiles(level());
    std::erase_if(left_, [&](const MapTile& tile) { return has(tile); });
    for (unsigned level = land_.level(); level-- > 0;) {
        for (const MapTile& tile : land_.tiles(level)) {
            if (!has(tile)) {
                climb(tile.down(0));
            }
        }
    }
}

void MapStock::close() { *this = {}; }

void MapStock::add(const MapTile& tile) {
    if (isOpen_ && done_.insert(tile).second) {
        climb(tile);
    }
}

void MapStock::climb(const MapTile& tile) {
    if (tile.level == 0) {
        return;
    }
    const MapTile wider = tile.up();
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        if (const MapTile part = wider.down(quarter); land_.has(part) && !has(part)) {
            return;
        }
    }
    joins_.push_back(wider);
}

std::optional<MapTile> MapStock::takeJoin() {
    if (joins_.empty()) {
        return std::nullopt;
    }
    const MapTile tile = joins_.front();
    joins_.pop_front();
    return tile;
}

std::optional<MapTile> MapStock::takeNearest(const MapTile& focus) {
    std::erase_if(left_, [&](const MapTile& tile) { return has(tile); });
    const auto best =
        std::ranges::min_element(left_, {}, [&](const MapTile& a) { return gapBetween(a, focus); });
    if (best == left_.end()) {
        return std::nullopt;
    }
    const MapTile tile = *best;
    left_.erase(best);
    return tile;
}

}  // namespace stageforge
