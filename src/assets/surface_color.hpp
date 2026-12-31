#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "assets/room_mesh.hpp"

namespace stageforge {

using Texel = std::array<float, 4>;

class PictureLevels {
public:
    class Levels {
    public:
        Levels(const stagekit::Image& full, float cut);
        Levels(std::vector<stagekit::Image> images, bool isReduced);

        [[nodiscard]] std::size_t size() const { return images_.size() + (full_ ? 1 : 0); }
        [[nodiscard]] const stagekit::Image& operator[](std::size_t level) const {
            return full_ == nullptr ? images_[level] : level == 0 ? *full_ : images_[level - 1];
        }
        [[nodiscard]] bool isReduced() const { return isReduced_; }
        [[nodiscard]] std::size_t bytes() const;

    private:
        void addSmaller(const stagekit::Image& last);

        const stagekit::Image* full_ = nullptr;
        std::vector<stagekit::Image> images_;
        bool isReduced_ = false;
    };

    void add(const MeshData& mesh);
    void put(const stagekit::Image& image, float cut, std::shared_ptr<const Levels> levels);
    [[nodiscard]] bool has(const stagekit::Image& image) const;
    [[nodiscard]] bool has(const stagekit::Image& image, float cut) const;
    [[nodiscard]] const Levels& of(const stagekit::Image& image, float cut = 0) const;

private:
    std::map<std::pair<const stagekit::Image*, float>, std::shared_ptr<const Levels>> levels_;
};

struct SurfacePoint {
    std::array<stagekit::Vec2, 4> uvs{};
    std::array<Texel, 2> colors{};
    std::array<std::array<float, 3>, kMostLayers> palettes{
        {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}}};
    float facing = 1;
};

class SurfaceColor {
public:
    SurfaceColor(const MeshData& mesh, const Batch& batch, const Texel& ownLook,
                 const PictureLevels& levels);

    [[nodiscard]] SurfacePoint corner(const MeshVertex& vertex) const;
    void setDetail(const std::array<float, 4>& uvAreaPerPixel);
    [[nodiscard]] Texel at(const SurfacePoint& point) const;
    [[nodiscard]] bool isCover() const {
        return cut_ > 0 && color_.isSmaller() != leafCut_.wholeWhenSmall;
    }
    [[nodiscard]] float clearAt(const SurfacePoint& point) const;

private:
    struct Source {
        const PictureLevels::Levels* levels = nullptr;
        const stagekit::Image* now = nullptr;
        LayerUv uv;
        std::array<bool, 2> clamps{};

        void setDetail(const std::array<float, 4>& uvAreaPerPixel);
        [[nodiscard]] bool isSmaller() const {
            return now != nullptr && (levels->isReduced() || now != &(*levels)[0]);
        }
        [[nodiscard]] Texel at(const SurfacePoint& point) const;
        [[nodiscard]] Texel colorAt(const SurfacePoint& point) const;
    };
    struct LayerSource {
        SurfaceLayer rule;
        Source color;
        Source detail;
        Source weight;
    };
    using Weights = std::array<float, kMostLayers>;
    using Texels = std::array<Texel, kMostLayers>;

    [[nodiscard]] Weights shares(const SurfacePoint& point, const Texels& details) const;
    [[nodiscard]] Weights raised(const Weights& flat, const Texels& details) const;
    [[nodiscard]] Texel mixedBy(const SurfacePoint& point, const Texels& colors,
                                const Texels& details, float& mask) const;
    [[nodiscard]] Texel stacked(const SurfacePoint& point, Texels& colors, const Texels& details,
                                float& mask) const;
    [[nodiscard]] Texel climbed(const SurfacePoint& point, const Texels& colors,
                                const Texels& details, float& mask) const;
    [[nodiscard]] Texel tinted(std::size_t layer, const Texel& color, float mask,
                               const SurfacePoint& point, const Texel& tint) const;
    void recolor(Texel& color, float mask) const;
    [[nodiscard]] float covered(float picture, const SurfacePoint& point) const;
    [[nodiscard]] float leafCover(float alpha, float facing) const;
    [[nodiscard]] float dirtCorner(const SurfacePoint& point) const;
    void soil(Texel& color, const SurfacePoint& point) const;
    [[nodiscard]] Texel layered(const SurfacePoint& point) const;
    [[nodiscard]] Texel plain(const SurfacePoint& point) const;

    std::array<float, 3> own_{};
    float ownShare_ = 0;
    stagekit::SurfaceRecolor recolor_;
    bool isLeaf_ = false;
    const stagekit::Image* palette_ = nullptr;
    int paletteRow_ = 0;
    std::size_t paletteChannel_ = 0;
    SurfaceFade fade_;
    Source fadeHeight_;
    float cut_ = 0;
    stagekit::LeafCut leafCut_;
    bool cutsByEdge_ = false;
    bool fadesByCorner_ = false;
    bool dropsClear_ = false;
    Source color_;
    Source mask_;
    Source surface_;
    LayerMix mix_ = LayerMix::Shares;
    LayerWeight weight_;
    std::vector<LayerSource> layers_;
    Source weightPicture_;
    Source tint_;
    stagekit::SurfaceDirt dirt_;
    Source dirtPicture_;
};

}  // namespace stageforge
