#include "ui/topics/topics.hpp"

#include <algorithm>
#include <cmath>
#include <format>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/json_numbers.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

std::string toText(const stagekit::Color& color) {
    return std::format("#{:02x}{:02x}{:02x}", color[0], color[1], color[2]);
}

stagekit::Color readColor(const std::string& text) {
    const auto part = [&](std::size_t at) {
        return static_cast<std::uint8_t>(std::stoul(text.substr(at, 2), nullptr, 16));
    };
    if (text.size() != 7 || text.front() != '#' ||
        text.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) {
        stagekit::fail("{} is not a color like #8090a0", text);
    }
    return {part(1), part(3), part(5), 255};
}

void setPart(PaintBrush& brush, const json& in, const char* name, std::uint8_t part) {
    if (const auto found = in.find(name); found != in.end()) {
        const auto on = found->get<bool>() ? part : std::uint8_t{0};
        brush.parts = static_cast<std::uint8_t>((brush.parts & ~part) | on);
    }
}

PaintBrush changedBrush(PaintBrush brush, const json& in) {
    if (const auto action = in.find("action"); action != in.end()) {
        brush.action = readPaintAction(action->get<std::string>());
    }
    if (const auto color = in.find("color"); color != in.end()) {
        const std::uint8_t alpha = brush.color[kAlphaChannel];
        brush.color = readColor(color->get<std::string>());
        brush.color[kAlphaChannel] = alpha;
    }
    if (const auto alpha = in.find("alpha"); alpha != in.end()) {
        brush.color[kAlphaChannel] = static_cast<std::uint8_t>(
            std::lround(std::clamp(stagekit::checkedNumber<float>(*alpha), 0.0F, 1.0F) * 255));
    }
    setPart(brush, in, "paintsColor", kPaintsColor);
    setPart(brush, in, "paintsAlpha", kPaintsAlpha);
    brush.radius = in.value("radius", brush.radius);
    brush.strength = in.value("strength", brush.strength);
    brush.softness = in.value("softness", brush.softness);
    brush.addsCorners = in.value("addsCorners", brush.addsCorners);
    brush.staysOnMaterial = in.value("staysOnMaterial", brush.staysOnMaterial);
    return brush;
}

json materialsOf(const PaintSheet* sheet) {
    json out = json::array();
    if (sheet == nullptr) {
        return out;
    }
    const std::vector<PaintGroup>& groups = sheet->groups();
    for (std::uint32_t index = 0; index < groups.size(); ++index) {
        out.push_back({{"name", groups[index].name},
                       {"takesColor", (groups[index].takes & kPaintsColor) != 0},
                       {"takesAlpha", (groups[index].takes & kPaintsAlpha) != 0},
                       {"note", groups[index].note},
                       {"painted", sheet->isPainted(index)}});
    }
    return out;
}

json paintMessage(const PaintTool& tool) {
    const PaintBrush& brush = tool.brush();
    const PaintSheet* sheet = tool.sheet();
    return {{"type", "paint"},
            {"ready", sheet != nullptr},
            {"problem", tool.problem()},
            {"action", nameOf(brush.action)},
            {"color", toText(brush.color)},
            {"alpha", static_cast<float>(brush.color[kAlphaChannel]) / 255},
            {"paintsColor", (brush.parts & kPaintsColor) != 0},
            {"paintsAlpha", (brush.parts & kPaintsAlpha) != 0},
            {"radius", brush.radius},
            {"smallest", tool.size() * PaintTool::kSmallest},
            {"largest", tool.size() * PaintTool::kLargest},
            {"strength", brush.strength},
            {"softness", brush.softness},
            {"addsCorners", brush.addsCorners},
            {"isFull", sheet != nullptr && sheet->isFull()},
            {"staysOnMaterial", brush.staysOnMaterial},
            {"view", nameOf(tool.view())},
            {"pointed", stagekit::orNull(tool.group())},
            {"materials", materialsOf(sheet)}};
}

}  // namespace

void addPaint(const UiPorts& ui, Editor& editor) {
    PaintTool& tool = editor.paintTool();
    ui.commands.add("paintBrush",
                    [&](const json& in) { tool.setBrush(changedBrush(tool.brush(), in)); });
    ui.commands.add("fillPaint",
                    [&](const json& in) { tool.fill(in.at("material").get<std::size_t>()); });
    ui.commands.add("clearPaint", [&](const json&) { tool.clear(); });
    ui.commands.add("paintView", [&](const json& in) {
        tool.setView(readPaintView(in.at("view").get<std::string>()));
    });
    ui.feed.watch([&] { return tool.revision(); }, [&] { return paintMessage(tool); });
}

}  // namespace stageforge
