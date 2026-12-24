#include "scene/rooms.hpp"

#include <algorithm>
#include <iterator>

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

void Rooms::show(std::optional<unsigned> room) {
    current_ = room;
    if (room) {
        (void)enter(room);
    }
}

void Rooms::place(const Scene& scene, const RoomGround& ground) {
    places_ = placeRooms(scene, groups(), ground);
    entered_ = placeOf(current_);
}

std::set<unsigned> Rooms::near() const {
    std::set<unsigned> out = shown();
    std::erase_if(out, [&](unsigned room) { return placeOf(room).cells() != entered_.cells(); });
    return out;
}

stagekit::Matrix Rooms::enter(std::optional<unsigned> room) {
    const stagekit::Matrix way = shift(room).inverse();
    entered_ = placeOf(room);
    return way;
}

stagekit::Matrix Rooms::shift(std::optional<unsigned> room) const {
    const stagekit::Matrix place = placeOf(room);
    return place.cells() == entered_.cells() ? stagekit::Matrix() : entered_.inverse() * place;
}

stagekit::Matrix Rooms::placeOf(std::optional<unsigned> room) const {
    const auto found = room ? places_.find(*room) : places_.end();
    return found != places_.end() ? found->second : stagekit::Matrix();
}

std::vector<std::set<unsigned>> Rooms::groups() const {
    std::vector<std::set<unsigned>> out;
    for (const unsigned room : all_) {
        std::set<unsigned> group{room};
        if (const auto found = neighbors_.find(room); found != neighbors_.end()) {
            std::ranges::set_intersection(found->second, all_, std::inserter(group, group.end()));
        }
        const auto apart = std::ranges::stable_partition(out, [&](const auto& other) {
            return std::ranges::none_of(other,
                                        [&](unsigned member) { return group.contains(member); });
        });
        for (const std::set<unsigned>& other : apart) {
            group.insert(other.begin(), other.end());
        }
        out.erase(apart.begin(), apart.end());
        out.push_back(std::move(group));
    }
    std::ranges::sort(out);
    return out;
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
