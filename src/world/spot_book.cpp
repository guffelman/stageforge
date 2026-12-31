#include "world/spot_book.hpp"

#include <algorithm>
#include <string>

namespace stageforge {

void SpotBook::open(const std::vector<stagekit::WorldSpot>& spots) {
    close();
    spots_ = &spots;
    for (const stagekit::WorldSpot& spot : spots) {
        index_.add(spot.title + ' ' + spot.group);
        if (std::ranges::find(groups_, spot.group) == groups_.end()) {
            groups_.push_back(spot.group);
        }
    }
    index_.finish();
    std::ranges::sort(groups_);
}

void SpotBook::close() {
    spots_ = nullptr;
    groups_.clear();
    index_ = {};
    ++revision_;
}

std::vector<std::uint32_t> SpotBook::search(std::string_view words, std::string_view group) const {
    if (spots_ == nullptr) {
        return {};
    }
    std::vector<std::uint32_t> out = index_.find(words);
    if (!group.empty()) {
        std::erase_if(out, [&](std::uint32_t spot) { return (*spots_)[spot].group != group; });
    }
    return out;
}

}  // namespace stageforge
