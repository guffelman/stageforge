#include "world/map_pictures.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <exception>
#include <format>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "assets/cover_levels.hpp"
#include "assets/picture_order.hpp"

namespace stageforge {
namespace {

using Clock = std::chrono::steady_clock;
using stagekit::Image;
using stagekit::WorldPicture;

constexpr int kLeastPixels = 32;
constexpr int kMostPixels = 2048;
constexpr std::size_t kSlotBytes = 256;
constexpr float kAnySide = std::numeric_limits<float>::infinity();

int longSide(const Image& image) { return std::max(image.width, image.height); }

float stretchOf(int width, int height) {
    const auto [least, most] = std::minmax({width, height});
    return std::sqrt(static_cast<float>(most) / static_cast<float>(least));
}

int sizeFor(float side) {
    const float most = std::clamp<float>(side, kLeastPixels, kMostPixels);
    return static_cast<int>(std::bit_floor(static_cast<unsigned>(most)));
}

std::vector<Image> imagesOf(const WorldPicture& picture) {
    if (picture.format != stagekit::PictureFormat::Rgba8 || !isSound(picture)) {
        throw std::runtime_error("the picture is not plain colour");
    }
    std::vector<Image> out;
    int width = picture.width;
    int height = picture.height;
    for (const stagekit::Bytes& level : picture.levels) {
        Image& image = out.emplace_back(width, height);
        std::array<std::uint8_t, 6> values{0, 0, 0, 0, 0, 255};
        for (std::size_t texel = 0; texel < image.pixels.size(); ++texel) {
            std::copy_n(level.begin() + static_cast<std::ptrdiff_t>(texel * 4), 4, values.begin());
            for (std::size_t channel = 0; channel < picture.channels.size(); ++channel) {
                image.pixels[texel][channel] =
                    values[static_cast<std::size_t>(picture.channels[channel])];
            }
        }
        width = std::max(width / 2, 1);
        height = std::max(height / 2, 1);
    }
    return out;
}

std::vector<Image> read(const stagekit::IWorlds& worlds, const std::string& key, int mostPixels) {
    return imagesOf(worlds.picture(key, {.mostPixels = mostPixels}));
}

std::vector<Image> covered(std::vector<Image> images, float cut) {
    Image full = std::move(images.front());
    std::vector<Image> out = coverLevels(full, cut);
    out.insert(out.begin(), std::move(full));
    return out;
}

}  // namespace

MapPictures::Levels MapPictures::get(const stagekit::IWorlds& worlds, const PictureNeed& need) {
    const Id id{need.key, need.cut};
    const float side = need.isWhole || need.side >= kMostPixels ? kAnySide : need.side;
    std::promise<Levels> promise;
    std::shared_future<Levels> known;
    std::uint64_t order = 0;
    {
        const std::scoped_lock lock(mutex_);
        Slot& slot = slots_[id];
        if (slot.levels.valid() && side <= slot.enoughFor) {
            known = slot.levels;
            order_.use(id);
        } else {
            order_.drop(id);
            order = ++reads_;
            slot = {.levels = promise.get_future().share(), .order = order, .enoughFor = side};
        }
    }
    if (known.valid()) {
        return known.get();
    }
    const Clock::time_point began = Clock::now();
    Answer answer = load(worlds, need);
    answer.seconds = std::chrono::duration<double>(Clock::now() - began).count();
    promise.set_value(answer.levels);
    keep(id, order, answer);
    return answer.levels;
}

MapPictures::Answer MapPictures::load(const stagekit::IWorlds& worlds, const PictureNeed& need) {
    try {
        const bool readsWhole = need.isWhole || need.cut > 0;
        int size = readsWhole ? 0 : sizeFor(need.side);
        std::vector<Image> images = read(worlds, need.key, size);
        const float stretch = stretchOf(images.front().width, images.front().height);
        const int wanted = sizeFor(need.side * stretch);
        if (!readsWhole && wanted > size && longSide(images.front()) >= size) {
            size = wanted;
            images = read(worlds, need.key, size);
        }
        bool isWhole = readsWhole || longSide(images.front()) < size;
        if (need.cut > 0) {
            images = covered(std::move(images), need.cut);
            const auto first = std::ranges::find_if(
                images, [&](const Image& image) { return longSide(image) <= wanted; });
            isWhole = first == images.begin();
            images.erase(images.begin(), std::min(first, std::prev(images.end())));
        }
        const float held = static_cast<float>(longSide(images.front())) / stretch;
        const std::scoped_lock lock(mutex_);
        ++count_.loaded;
        return {std::make_shared<const PictureLevels::Levels>(std::move(images), !isWhole),
                isWhole ? kAnySide : std::nextafter(2 * held, 0.0F)};
    } catch (const std::exception& error) {
        const std::scoped_lock lock(mutex_);
        if (count_.missing++ == 0) {
            count_.problem = std::format("{}: {}", need.key, error.what());
        }
        return {nullptr, kAnySide};
    }
}

void MapPictures::keep(const Id& id, std::uint64_t order, const Answer& answer) {
    const std::scoped_lock lock(mutex_);
    const auto found = slots_.find(id);
    if (found == slots_.end() || found->second.order != order) {
        return;
    }
    Slot& slot = found->second;
    slot.enoughFor = std::fmax(slot.enoughFor, answer.enoughFor);
    order_.keep(id, {.seconds = answer.seconds,
                     .bytes = kSlotBytes + (answer.levels ? answer.levels->bytes() : 0)});
    while (order_.bytes() > limit_) {
        slots_.erase(*order_.takeLeast());
    }
    count_.bytes = order_.bytes();
}

MapPictures::Count MapPictures::count() const {
    const std::scoped_lock lock(mutex_);
    return count_;
}

}  // namespace stageforge
