#include "scene/rooms.hpp"

#include "stagekit/formats/layout.hpp"

namespace stageforge {
namespace {

constexpr std::uint8_t kRoomMask = 0x3F;
constexpr std::size_t kEntrySize = 4;
constexpr std::size_t kListAt = 4;

std::set<unsigned> neighbors(const stagekit::Reader& stage, std::size_t entry) {
    std::set<unsigned> out;
    const std::size_t list = stage.at<std::uint32_t>(entry + kListAt);
    for (std::size_t index = 0; index < stage.at<std::uint8_t>(entry); ++index) {
        out.insert(stage.at<std::uint8_t>(list + index) & kRoomMask);
    }
    return out;
}

}  // namespace

Rooms::Rooms(const Scene& scene) {
    for (const LayoutFile& file : scene.files()) {
        if (file.room) {
            all_.insert(*file.room);
            continue;
        }
        const stagekit::Layout layout = stagekit::Layout::read(file.original);
        const auto* table = layout.find("RTBL");
        if (table == nullptr) {
            continue;
        }
        const stagekit::Reader entries(table->data);
        for (unsigned room = 0; room < table->count; ++room) {
            neighbors_[room] = neighbors(stagekit::Reader(file.original),
                                         entries.at<std::uint32_t>(room * kEntrySize));
        }
    }
}

bool Rooms::shows(std::optional<unsigned> room) const {
    if (!room || !current_ || room == current_) {
        return true;
    }
    const auto found = neighbors_.find(*current_);
    return found != neighbors_.end() && found->second.contains(*room);
}

std::set<unsigned> Rooms::shown() const {
    std::set<unsigned> out;
    for (const unsigned room : all_) {
        if (shows(room)) {
            out.insert(room);
        }
    }
    return out;
}

}  // namespace stageforge
