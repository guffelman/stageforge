#include "scene/material_json.hpp"

#include <array>
#include <charconv>
#include <format>
#include <nlohmann/json.hpp>
#include <string_view>

#include "stagekit/utility/names.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
using stagekit::AlphaMode;
using stagekit::Color;

constexpr std::array<std::string_view, 3> kAlphaNames{"opaque", "cutout", "blend"};

std::string toText(const Color& color) {
    return std::format("#{:02x}{:02x}{:02x}{:02x}", color[0], color[1], color[2], color[3]);
}

Color readColor(const std::string& text) {
    std::uint32_t value = 0;
    const char* const end = text.data() + text.size();
    if (text.size() != 9 || text.front() != '#' ||
        std::from_chars(text.data() + 1, end, value, 16).ptr != end) {
        stagekit::fail("{} is not a color like #8090a0ff", text);
    }
    return {static_cast<std::uint8_t>(value >> 24U), static_cast<std::uint8_t>(value >> 16U),
            static_cast<std::uint8_t>(value >> 8U), static_cast<std::uint8_t>(value)};
}

json colorsToJson(const std::map<std::string, Color>& colors) {
    json out = json::object();
    for (const auto& [name, color] : colors) {
        out[name] = toText(color);
    }
    return out;
}

std::string_view nameOf(AlphaMode mode) { return kAlphaNames[static_cast<std::size_t>(mode)]; }

}  // namespace

json materialToJson(const MaterialEdit& material) {
    json out = json::object();
    if (material.alpha) {
        out["alpha"] = nameOf(*material.alpha);
    }
    if (material.doubleSided) {
        out["doubleSided"] = *material.doubleSided;
    }
    if (!material.colors.empty()) {
        out["colors"] = colorsToJson(material.colors);
    }
    if (material.hasEffect) {
        out["hasEffect"] = true;
    }
    return out;
}

json lookToJson(const stagekit::MaterialLook& look) {
    return {{"alpha", look.alpha ? json(nameOf(*look.alpha)) : json(nullptr)},
            {"doubleSided", look.doubleSided},
            {"colors", colorsToJson(look.colors)}};
}

void readMaterial(const json& in, MaterialEdit& material) {
    if (const auto alpha = in.find("alpha"); alpha != in.end()) {
        material.alpha = stagekit::fromName<AlphaMode>(kAlphaNames, "kind of surface",
                                                       alpha->get<std::string>());
    }
    if (const auto sides = in.find("doubleSided"); sides != in.end()) {
        material.doubleSided = sides->get<bool>();
    }
    material.hasEffect = in.value("hasEffect", material.hasEffect);
    if (const auto colors = in.find("colors"); colors != in.end()) {
        for (const auto& [name, color] : colors->items()) {
            material.colors[name] = readColor(color.get<std::string>());
        }
    }
}

}  // namespace stageforge
