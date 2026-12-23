#include "assets/material.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <numbers>

#include "stagekit/formats/material_fields.hpp"

namespace stageforge {
namespace {

using stagekit::Material;
namespace field = stagekit::field;

constexpr std::uint32_t kIdentityMatrix = 60;
constexpr std::uint32_t kFirstTexMatrix = 30;
constexpr std::size_t kEffectMatrix = 0x24;
constexpr std::uint8_t kTranslucentMode = 4;
constexpr std::uint32_t kFogToWhite = 6;
constexpr std::uint32_t kFogToBlack = 7;

class Values {
public:
    explicit Values(const Material& material) : material_(material) {}

    [[nodiscard]] std::optional<stagekit::Reader> at(std::size_t field, std::size_t index) const {
        const auto found = material_.values.find(field + index * 2);
        if (found == material_.values.end()) {
            return std::nullopt;
        }
        return stagekit::Reader(found->second);
    }

    [[nodiscard]] std::uint32_t byte(std::size_t field, std::size_t at,
                                     std::uint32_t fallback) const {
        const auto value = this->at(field, 0);
        return value && at < value->size() ? value->at<std::uint8_t>(at) : fallback;
    }

    [[nodiscard]] Float4 color(std::size_t field, std::size_t index, float fallback) const {
        const auto value = at(field, index);
        if (!value) {
            return {fallback, fallback, fallback, fallback};
        }
        Float4 out{};
        for (std::size_t part = 0; part < out.size(); ++part) {
            out[part] = value->size() == 8
                            ? static_cast<float>(value->at<std::int16_t>(part * 2)) / 255
                            : static_cast<float>(value->at<std::uint8_t>(part)) / 255;
        }
        return out;
    }

private:
    const Material& material_;
};

struct PackedByte {
    std::size_t at;
    unsigned shift;
};

std::uint32_t packed(const stagekit::Reader& in, std::initializer_list<PackedByte> bytes) {
    std::uint32_t out = 0;
    for (const auto& [at, shift] : bytes) {
        out |= std::uint32_t{in.at<std::uint8_t>(at)} << shift;
    }
    return out;
}

// Angles are 16 bit, 32768 is half a turn. Maya turns a texture about its corner, others about
// center.
std::array<Float4, 2> textureMatrix(const stagekit::TextureTransform& transform,
                                    const stagekit::Vec2& center, bool maya) {
    const float angle = transform.angle * std::numbers::pi_v<float> / 32768;
    const float sin = std::sin(angle);
    const float cos = std::cos(angle);
    const auto& [scaleU, scaleV] = transform.scale;
    if (maya) {
        const float x = transform.offset.u - 0.5F;
        const float y = transform.offset.v - 0.5F;
        return {{{scaleU * cos, scaleV * sin, 0, x * cos - sin * (y + scaleV) + 0.5F},
                 {-scaleU * sin, scaleV * cos, 0, -x * sin - cos * (y + scaleV) + 0.5F}}};
    }
    const float a = scaleU * cos;
    const float b = scaleU * sin;
    const float c = scaleV * sin;
    const float d = scaleV * cos;
    return {{{a, -b, 0, -a * center.u + b * center.v + center.u + transform.offset.u},
             {c, d, 0, -c * center.u - d * center.v + center.v + transform.offset.v}}};
}

// J3DTexMtxMode: 1, 6, 7 and 10 are environment maps, 8 projects from the world, 9 from the view.
std::uint32_t projection(std::uint8_t mode) {
    switch (mode) {
        case 1:
        case 6:
        case 7:
        case 10: return kEnvironmentMap;
        case 9: return kScreenProjection;
        case 8: return kWorldProjection;
        default: return 0;
    }
}

std::array<Float4, 3> readProjector(const stagekit::Reader& in) {
    const auto effect = [&](std::size_t row, std::size_t column) {
        return in.at<float>(kEffectMatrix + (row * 4 + column) * 4);
    };
    std::array<Float4, 3> out{};
    for (std::size_t column = 0; column < 4; ++column) {
        const float depth = effect(2, column);
        out[0][column] = 0.5F * (effect(0, column) + depth);
        out[1][column] = 0.5F * (depth - effect(1, column));
        out[2][column] = depth;
    }
    return out;
}

void readMatrix(const stagekit::Reader& in, std::size_t index, VertexMaterial& out) {
    const auto mode = in.at<std::uint8_t>(1);
    const std::uint32_t kind = projection(mode & 0x3F);
    out.projections[index / 4][index % 4] = kind;
    if (kind == kWorldProjection) {
        out.projector = readProjector(in);
    }
    if ((mode & 0x80) != 0) {
        out.mayaMatrices |= 1U << index;
    }
    out.center = {in.at<float>(4), in.at<float>(8)};
    out.setMatrix(index, {{in.at<float>(0x10), in.at<float>(0x14)},
                          static_cast<float>(in.at<std::int16_t>(0x18)),
                          {in.at<float>(0x1C), in.at<float>(0x20)}});
}

std::uint32_t alphaTest(const Values& values) {
    const auto in = values.at(field::kAlphaComp, 0);
    return in ? packed(*in, {{0, 0}, {3, 3}, {2, 6}, {1, 8}, {4, 16}}) : 7U | 7U << 3;
}

Uint4 tevStage(const Material& material, const Values& values, std::size_t index) {
    const auto in = values.at(field::kTevStage, index);
    if (!in) {
        return {};
    }
    Uint4 out{
        packed(*in, {{1, 0}, {2, 4}, {3, 8}, {4, 12}, {10, 16}, {11, 19}, {12, 22}, {13, 25}}),
        packed(*in, {{5, 0},
                     {6, 4},
                     {7, 6},
                     {8, 8},
                     {9, 9},
                     {14, 16},
                     {15, 20},
                     {16, 22},
                     {17, 24},
                     {18, 25}}),
        0xFFFFFF, 0};
    if (const auto order = values.at(field::kTevOrder, index)) {
        out[2] = packed(*order, {{0, 0}, {1, 8}, {2, 16}});
    }
    const auto pick = [&](std::size_t field) {
        const std::uint32_t value = material.record[field + index];
        return value == 0xFF ? 0U : value;
    };
    out[3] = pick(field::kTevKColorSel) | pick(field::kTevKAlphaSel) << 8;
    if (const auto swap = values.at(field::kTevSwap, index)) {
        out[3] |= packed(*swap, {{0, 16}, {1, 24}});
    }
    return out;
}

// The game's dKy_bg_MAxx_proc sets these colors and fog types while it draws.
Effect effectOf(unsigned number) {
    switch (number) {
        case 0:
        case 1:
        case 4: return Effect::MA01;
        case 3:
        case 17:
        case 19: return Effect::MA03;
        case 9: return Effect::MA09;
        case 13:
        case 20: return Effect::MA13;
        case 14: return Effect::MA14;
        case 16: return Effect::MA16;
        default: return Effect::None;
    }
}

std::uint32_t fogType(std::uint32_t type, unsigned number) {
    if (type == 0) {
        return 0;
    }
    switch (number) {
        case 3:
        case 17:
        case 19:
        case 20: return kFogToBlack;
        case 9: return kFogToWhite;
        default: return type;
    }
}

}  // namespace

void VertexMaterial::setMatrix(std::size_t matrix, const stagekit::TextureTransform& transform) {
    if (matrix < 8) {
        const bool maya = (mayaMatrices >> matrix & 1U) != 0;
        const auto [s, t] = textureMatrix(transform, center, maya);
        matrices[matrix * 2] = s;
        matrices[matrix * 2 + 1] = t;
    }
}

void VertexMaterial::setOffset(std::size_t matrix, const stagekit::Vec2& offset) {
    matrices[matrix * 2][3] = offset.u;
    matrices[matrix * 2 + 1][3] = offset.v;
}

VertexMaterial vertexMaterial(const Material& material) {
    const Values values(material);
    VertexMaterial out;
    out.texGenCount = std::min(values.byte(field::kTexGenNum, 0, 0), 8U);
    for (std::size_t slot = 0; slot < 2; ++slot) {
        out.matColor[slot] = values.color(field::kMatColor, slot, 1);
        out.ambColor[slot] = values.color(field::kAmbColor, slot, 0.2F);
    }
    for (std::size_t channel = 0; channel < 4; ++channel) {
        if (const auto in = values.at(field::kColorChan, channel)) {
            out.channels[channel] = packed(*in, {{0, 0}, {1, 1}, {2, 8}, {3, 16}, {4, 18}});
            if (in->at<std::uint8_t>(5) == 1) {
                out.channels[channel] |= 4U;
            }
        }
    }
    for (std::size_t index = 0; index < 8; ++index) {
        out.texGens[index / 4][index % 4] = kPlainTexGen;
        if (const auto in = values.at(field::kTexCoord, index)) {
            const std::uint32_t matrix = in->at<std::uint8_t>(2);
            std::uint32_t slot = kNoMatrix;
            if (matrix >= kFirstTexMatrix && matrix < kIdentityMatrix) {
                slot = (matrix - kFirstTexMatrix) / 3;
            }
            out.texGens[index / 4][index % 4] = packed(*in, {{0, 0}, {1, 8}}) | slot << 16;
        }
        if (const auto in = values.at(field::kTexMtx, index)) {
            readMatrix(*in, index, out);
        } else {
            out.matrices[index * 2] = {1, 0, 0, 0};
            out.matrices[index * 2 + 1] = {0, 1, 0, 0};
        }
    }
    return out;
}

PixelMaterial pixelMaterial(const Material& material) {
    const Values values(material);
    PixelMaterial out;
    out.stageCount = std::min(values.byte(field::kTevStageNum, 0, 1), 16U);
    out.alphaTest = alphaTest(values);
    for (std::size_t slot = 0; slot < 4; ++slot) {
        out.colors[slot] = values.color(field::kTevColor, slot, 0);
        out.konst[slot] = values.color(field::kTevKColor, slot, 1);
        const auto table = values.at(field::kTevSwapTable, slot);
        out.swaps[slot] = table ? packed(*table, {{0, 0}, {1, 2}, {2, 4}, {3, 6}}) : kNoSwap;
    }
    for (std::size_t index = 0; index < out.stageCount; ++index) {
        out.stages[index] = tevStage(material, values, index);
    }
    const unsigned number = effectNumber(material).value_or(0xFF);
    out.effect = effectOf(number);
    out.fog = fogType(values.byte(field::kFog, 0, 0), number);
    return out;
}

RenderState renderState(const Material& material) {
    const Values values(material);
    RenderState out;
    out.blend = static_cast<std::uint8_t>(values.byte(field::kBlend, 0, 0));
    out.source = static_cast<std::uint8_t>(values.byte(field::kBlend, 1, 4));
    out.target = static_cast<std::uint8_t>(values.byte(field::kBlend, 2, 5));
    out.cull = static_cast<std::uint8_t>(std::min(values.byte(field::kCullMode, 3, 0), 3U));
    out.depthTest = kDepthAlways;
    if (values.byte(field::kZMode, 0, 1) != 0) {
        out.depthTest = static_cast<std::uint8_t>(values.byte(field::kZMode, 1, 3));
    }
    out.writesDepth = values.byte(field::kZMode, 2, 1) != 0;
    return out;
}

bool isTranslucent(const Material& material) { return material.record[0] == kTranslucentMode; }

std::optional<unsigned> effectNumber(const Material& material) {
    const std::string_view name = material.name;
    unsigned number = 0;
    if (name.size() < 7 || name.substr(3, 2) != "MA" ||
        std::from_chars(name.data() + 5, name.data() + 7, number).ec != std::errc{}) {
        return std::nullopt;
    }
    return number;
}

}  // namespace stageforge
