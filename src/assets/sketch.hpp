#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/picture_demand.hpp"
#include "assets/surface_color.hpp"
#include "scene/day_light.hpp"
#include "scene/water_light.hpp"
#include "stagekit/formats/image.hpp"

namespace stageforge {

struct SketchSize {
    int width = 0;
    int height = 0;
};

[[nodiscard]] stagekit::Matrix viewFromAbove(const stagekit::Bounds& shown, SketchSize size);
[[nodiscard]] stagekit::Matrix viewFromFront(const stagekit::Bounds& shown, SketchSize size);

class IWaterSheet {
public:
    virtual ~IWaterSheet() = default;

    [[nodiscard]] virtual std::optional<float> height(int x, int y) const = 0;
    [[nodiscard]] virtual WaterTone tone(int x, int y, float path) const = 0;
    [[nodiscard]] virtual bool colorsModels() const { return false; }
};

[[nodiscard]] stagekit::Color shownAs(const stagekit::Tone& seen, const DayLight& day);

struct KeyedPicture {
    const stagekit::Image* image = nullptr;
    std::string key;
    float cut = 0;
    bool isWhole = false;
};

class SketchModel {
public:
    explicit SketchModel(ActorData model);
    SketchModel(const SketchModel&) = delete;
    SketchModel& operator=(const SketchModel&) = delete;

    [[nodiscard]] const stagekit::Bounds& bounds() const { return bounds_; }
    [[nodiscard]] std::size_t bytes() const;
    [[nodiscard]] const PictureLevels& levels() const { return levels_; }
    [[nodiscard]] std::span<const KeyedPicture> keyed() const { return keyed_; }

private:
    friend class Sketch;

    struct KeyedUse {
        std::size_t keyed = 0;
        LayerUv uv;
    };
    struct Reader {
        const MeshData* mesh = nullptr;
        const Batch* batch = nullptr;
        std::vector<KeyedUse> uses;
    };

    void addKeyed(const MeshData& mesh);

    std::vector<MeshData> meshes_;
    PictureLevels levels_;
    std::vector<KeyedPicture> keyed_;
    std::vector<Reader> readers_;
    stagekit::Bounds bounds_;
};

class Sketch {
public:
    static constexpr int kSamples = 2;

    Sketch(SketchSize size, const stagekit::Matrix& toPicture);

    void flood(std::shared_ptr<const IWaterSheet> water) { water_ = std::move(water); }
    void draw(const SketchModel& model, const stagekit::Matrix& place,
              const Texel& ownLook = {1, 1, 1, 1}, std::uint32_t rank = 0) {
        draw(model, model.levels(), place, ownLook, rank);
    }
    void draw(const SketchModel& model, const PictureLevels& pictures,
              const stagekit::Matrix& place, const Texel& ownLook, std::uint32_t rank);
    void measure(const SketchModel& model, const stagekit::Matrix& place,
                 std::span<PictureDemand> demands) const;
    void keep();
    [[nodiscard]] bool empty() const { return isEmpty_; }
    [[nodiscard]] bool showsWater() const { return showsWater_; }
    [[nodiscard]] float roomIn(const stagekit::Bounds& scene) const;
    void cover();
    [[nodiscard]] bool hides(const stagekit::Bounds& scene) const;
    [[nodiscard]] stagekit::Image finish();

private:
    struct Corner {
        stagekit::Vec3 at;
        SurfacePoint surface;
        SideLight light;
    };
    struct Paint {
        float cut = 0;
        Layer layer = Layer::Solid;
        std::uint32_t rank = 0;
        bool isWater = false;
    };
    struct Film {
        std::uint32_t at = 0;
        float depth = 0;
        stagekit::Tone color{};
        float opacity = 0;
        Layer layer = Layer::Blended;
        std::uint32_t rank = 0;
        bool isWater = false;
    };

    void fill(const std::array<Corner, 3>& corners, SurfaceColor& surface, const Paint& paint);
    struct Blocks {
        std::size_t left = 0;
        std::size_t right = 0;
        std::size_t top = 0;
        std::size_t bottom = 0;
        float nearest = 0;

        [[nodiscard]] bool empty() const { return right <= left || bottom <= top; }
    };
    struct Band {
        std::vector<Film> films;
        std::size_t most = 0;
    };

    [[nodiscard]] Blocks blocksOf(const stagekit::Bounds& scene) const;
    void push(const Film& film);
    void dropHidden(Band& band);
    void settle(bool isLast);
    void settle(std::size_t band, bool isLast);
    [[nodiscard]] stagekit::Color settled(std::size_t at, std::span<const Film> films);

    stagekit::Matrix toPicture_;
    DayLight day_ = clearNoon();
    stagekit::Image picture_;
    std::vector<stagekit::Tone> solid_;
    std::shared_ptr<const IWaterSheet> water_;
    std::vector<float> nearest_;
    std::vector<std::uint32_t> ranks_;
    std::vector<Band> bands_;
    std::vector<std::uint32_t> emptyBlocks_;
    std::vector<float> floors_;
    int blocksAcross_ = 0;
    int blocksDown_ = 0;
    bool isEmpty_ = true;
    bool showsWater_ = false;
};

[[nodiscard]] stagekit::Image reduced(const stagekit::Image& image, int by);

}  // namespace stageforge
