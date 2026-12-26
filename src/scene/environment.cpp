#include "scene/environment.hpp"

#include <algorithm>
#include <iterator>

#include "stagekit/formats/layout.hpp"
#include "stagekit/stage/light_records.hpp"

namespace stageforge {
namespace {

using stagekit::Layout;
using stagekit::Reader;
namespace palette = stagekit::records::palette;
namespace sky = stagekit::records::sky;

constexpr std::size_t kLampSize = 0x20;

float readUnit(const Reader& in, std::size_t at) {
    return static_cast<float>(in.at<std::uint8_t>(at)) / 255;
}

Float4 readRgb(const Reader& in, std::size_t at) {
    return {readUnit(in, at), readUnit(in, at + 1), readUnit(in, at + 2), 1};
}

Float4 readRgba(const Reader& in, std::size_t at) {
    return {readUnit(in, at), readUnit(in, at + 1), readUnit(in, at + 2), readUnit(in, at + 3)};
}

SkyColors readSky(const Reader& in, std::size_t at) {
    SkyColors out{.dome = readRgb(in, at + sky::kDome),
                  .cloudTop = readRgb(in, at + sky::kCloudTop),
                  .cloudBase = readRgb(in, at + sky::kClouds),
                  .cloudShade = readRgba(in, at + sky::kCloudShade),
                  .outerHaze = readRgba(in, at + sky::kHorizon),
                  .innerHaze = readRgba(in, at + sky::kInnerHorizon)};
    out.cloudBase[3] = out.cloudShade[3];
    for (std::size_t part = 0; part < 3; ++part) {
        if (out.outerHaze[part] + out.dome[part] + out.cloudTop[part] > 0) {
            out.visible = true;
        }
    }
    return out;
}

Palette readPalette(const Reader& in, std::size_t at, const Layout::Chunk* skies) {
    Palette out;
    out.actor = readRgb(in, at + palette::kActorShade);
    for (std::size_t slot = 0; slot < out.ground.size(); ++slot) {
        out.ground[slot] = readRgb(in, at + palette::kShade + slot * 3);
        if (slot > 0) {
            out.ground[slot][3] = readUnit(in, at + palette::kShadeAlpha + slot);
        }
    }
    for (std::size_t slot = 0; slot < out.lamps.size(); ++slot) {
        out.lamps[slot] = readRgb(in, at + palette::kSunlight + slot * 3);
    }
    out.fogColor = readRgb(in, at + palette::kFog);
    out.fogStart = in.at<float>(at + palette::kFogStart);
    out.fogEnd = in.at<float>(at + palette::kFogEnd);
    const float groundLight =
        static_cast<float>(in.at<std::uint8_t>(at + palette::kGroundLight)) / 100;
    out.groundLight = groundLight > 2 ? 1 : groundLight;
    out.cloudShadow = readUnit(in, at + palette::kCloudShadow);
    out.sky.dome = out.fogColor;
    const std::size_t skyRow = in.at<std::uint8_t>(at + palette::kSky);
    if (skies != nullptr && skyRow < skies->count) {
        out.sky = readSky(Reader(skies->data), skyRow * stagekit::records::kSkySize);
    }
    return out;
}

LayerPalettes readLayer(const Layout& layout, char layer) {
    const auto chunk = [&](const std::string& kind) {
        const auto* found = layout.find(kind + layer);
        return found != nullptr ? found : layout.find(kind + '0');
    };
    const auto* palettes = chunk("PAL");
    const auto* times = chunk("Col");
    const auto* rooms = chunk("Env");
    const auto* skies = chunk("VRB");
    if (palettes == nullptr || times == nullptr || rooms == nullptr) {
        return {};
    }
    const Reader paletteData(palettes->data);
    const Reader timeData(times->data);
    const Reader roomData(rooms->data);
    LayerPalettes out;
    for (std::size_t index = 0; index < palettes->count; ++index) {
        out.palettes.push_back(
            readPalette(paletteData, index * stagekit::records::kPaletteSize, skies));
    }
    for (std::size_t index = 0; index < times->count; ++index) {
        auto& row = out.times.emplace_back();
        std::ranges::copy(timeData.slice(index * stagekit::records::kScheduleSize, row.size()),
                          row.begin());
    }
    for (std::size_t index = 0; index < rooms->count; ++index) {
        out.rooms.push_back(roomData.at<std::uint8_t>(index * stagekit::kEnvironmentSize));
    }
    return out;
}

RoomSettings readSettings(const Layout& room) {
    RoomSettings out;
    out.wind = Wind::of(room);
    if (const auto* settings = room.find("FILI")) {
        const Reader in(settings->data);
        const std::uint32_t percent = in.at<std::uint32_t>(0) >> 7U & 0xFFU;
        out.grassLight = percent == 0xFF ? 1 : static_cast<float>(percent) / 100;
        out.seaLevel = in.at<float>(4);
    }
    return out;
}

std::vector<RoomLamp> readLamps(const stagekit::Bytes& records) {
    const Reader in(records);
    std::vector<RoomLamp> out;
    for (std::size_t index = 0; index < records.size() / kLampSize; ++index) {
        const std::size_t at = index * kLampSize;
        out.push_back({.position = in.vec3(at),
                       .radius = in.at<float>(at + 0x0C),
                       .direction = {in.at<float>(at + 0x10), in.at<float>(at + 0x14)},
                       .cone = in.at<float>(at + 0x18),
                       .coneShape = in.at<std::uint8_t>(at + 0x1C),
                       .falloff = in.at<std::uint8_t>(at + 0x1D)});
    }
    return out;
}

std::set<unsigned> outdoorRooms(const stagekit::Bytes& data, const Layout& layout,
                                std::string_view stage) {
    const auto* table = layout.find("RTBL");
    if (table == nullptr || stage.starts_with("D_MN07") || stage.starts_with("D_MN09") ||
        stage == "F_SP200") {
        return {};
    }
    std::set<unsigned> out;
    for (unsigned room = 0; room < table->count; ++room) {
        const std::size_t entry = Reader(table->data).at<std::uint32_t>(room * 4);
        if ((Reader(data).at<std::uint8_t>(entry + 2) & stagekit::records::kSkyShown) != 0) {
            out.insert(room);
        }
    }
    return out;
}

void readStage(const stagekit::Bytes& data, const std::string& stage, unsigned layer,
               Environment& out) {
    const Layout layout = Layout::read(data);
    out.outdoor = outdoorRooms(data, layout, stage);
    out.layers['0'] = readLayer(layout, '0');
    const auto* chunk = layout.find("EVLY");
    if (chunk == nullptr) {
        return;
    }
    const Reader in(chunk->data);
    for (std::size_t room = 0; room < chunk->count; ++room) {
        const std::size_t index = in.at<std::uint8_t>(room * kLayers.size() + layer);
        const char name = index < kLayers.size() ? kLayers[index] : '0';
        out.roomLayers.push_back(name);
        if (!out.layers.contains(name)) {
            out.layers[name] = readLayer(layout, name);
        }
    }
}

}  // namespace

std::vector<RoomLamp> roomLamps(const std::vector<stagekit::Lamp>& lamps) {
    std::vector<RoomLamp> out(stagekit::kSkyLamps);
    std::ranges::copy(readLamps(stagekit::packLamps(lamps)), std::back_inserter(out));
    for (std::size_t index = 0; index < lamps.size(); ++index) {
        const auto& [red, green, blue] = lamps[index].color;
        out[stagekit::kSkyLamps + index].color =
            Float4{static_cast<float>(red) / 255, static_cast<float>(green) / 255,
                   static_cast<float>(blue) / 255, 1};
    }
    return out;
}

Environment readEnvironment(const Scene& scene, unsigned layer) {
    Environment out;
    for (const LayoutFile& file : scene.files()) {
        if (!file.room) {
            readStage(file.original, scene.stage(), layer, out);
            continue;
        }
        const Layout room = Layout::read(file.original);
        out.settings[*file.room] = readSettings(room);
        if (const auto* lamps = room.find(std::string("LGT") + kLayers[layer])) {
            out.lamps[*file.room] = readLamps(lamps->data);
        }
    }
    return out;
}

Environment readEnvironment(const stagekit::Daylight& light) {
    Layout layout;
    for (const Layout::Chunk& chunk : stagekit::makeEnvironment(light, {}).records) {
        layout.add(chunk.tag, chunk.count, chunk.data);
    }
    Environment out;
    out.layers['0'] = readLayer(layout, '0');
    out.settings[0].wind = Wind::of({});
    out.outdoor = {0};
    return out;
}

}  // namespace stageforge
