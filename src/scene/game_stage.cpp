#include "scene/game_stage.hpp"

#include <charconv>
#include <set>

#include "stagekit/formats/layout.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kStages = "/res/Stage/";
constexpr std::string_view kRoomEnd = "_00.arc";
constexpr std::size_t kOffsetSize = 12;

std::optional<unsigned> roomOf(std::string_view file) {
    if (!file.starts_with('R') || !file.ends_with(kRoomEnd)) {
        return std::nullopt;
    }
    const std::string_view digits = file.substr(1, file.size() - 1 - kRoomEnd.size());
    const char* last = digits.data() + digits.size();
    unsigned room = 0;
    const auto [end, error] = std::from_chars(digits.data(), last, room);
    if (error != std::errc{} || end != last) {
        return std::nullopt;
    }
    return room;
}

std::optional<LayoutFile> layoutIn(stagekit::Disc& disc, const std::string& path,
                                   std::string_view name, std::optional<unsigned> room) {
    const stagekit::Archive archive = disc.archive(path);
    for (const auto& [folder, files] : archive.folders()) {
        if (const auto found = files.find(name); found != files.end()) {
            return LayoutFile{path, folder + "/" + found->first, room, found->second};
        }
    }
    return std::nullopt;
}

}  // namespace

std::vector<std::string> stageNames(const stagekit::Disc& disc) {
    std::set<std::string> names;
    for (const std::string& path : disc.files()) {
        if (path.starts_with(kStages) && path.ends_with(".arc")) {
            const std::string_view rest = std::string_view(path).substr(kStages.size());
            names.emplace(rest.substr(0, rest.find('/')));
        }
    }
    return {names.begin(), names.end()};
}

Scene openStage(stagekit::Disc& disc, const std::string& stage) {
    const std::string folder = std::string(kStages) + stage + "/";
    std::vector<LayoutFile> files;
    for (const std::string& path : disc.files()) {
        if (!path.starts_with(folder)) {
            continue;
        }
        const std::string_view name = std::string_view(path).substr(folder.size());
        const std::optional<unsigned> room = roomOf(name);
        if (!room && name != "STG_00.arc") {
            continue;
        }
        if (auto file = layoutIn(disc, path, room ? "room.dzr" : "stage.dzs", room)) {
            files.push_back(std::move(*file));
        }
    }
    if (files.empty()) {
        stagekit::fail("stage {} has nothing to edit", stage);
    }
    return {stage, std::move(files)};
}

std::map<unsigned, stagekit::Placement> roomOffsets(const Scene& scene) {
    std::map<unsigned, stagekit::Placement> out;
    for (const LayoutFile& file : scene.files()) {
        if (file.room) {
            continue;
        }
        const stagekit::Layout layout = stagekit::Layout::read(file.original);
        const auto* chunk = layout.find("MULT");
        if (chunk == nullptr) {
            continue;
        }
        const stagekit::Reader in(chunk->data);
        for (std::size_t index = 0; index < chunk->count; ++index) {
            const std::size_t at = index * kOffsetSize;
            stagekit::Placement& offset = out[in.at<std::uint8_t>(at + 10)];
            offset.position = {in.at<float>(at), 0, in.at<float>(at + 4)};
            offset.degrees.y =
                static_cast<float>(in.at<std::int16_t>(at + 8)) * stagekit::kDegreesPerUnit;
        }
    }
    return out;
}

}  // namespace stageforge
