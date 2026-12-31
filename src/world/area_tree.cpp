#include "world/area_tree.hpp"

#include <algorithm>
#include <ranges>

#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kWorld = "world";
constexpr std::size_t kOpenWhenFound = 60;

template <typename Things>
std::vector<std::uint32_t> everyOne(const Things& things) {
    const auto ids = std::views::iota(std::uint32_t{0}, static_cast<std::uint32_t>(things.size()));
    return {ids.begin(), ids.end()};
}

}  // namespace

void AreaTree::open(const std::shared_ptr<const OpenPlace>& place) {
    close();
    place_ = place;
    open_ = {std::string(kWorld)};
    gather();
}

void AreaTree::close() {
    place_.reset();
    markers_.reset();
    words_.clear();
    turned_.clear();
    contents_.clear();
    rows_.clear();
    selected_.reset();
    shown_.reset();
    ++revision_;
}

void AreaTree::follow(const std::shared_ptr<const MarkerList>& markers) {
    if (place_ != nullptr && markers_ != markers) {
        markers_ = markers;
        gather();
    }
}

void AreaTree::search(const std::string& words) {
    if (words_ != words && place_ != nullptr) {
        words_ = words;
        turned_.clear();
        gather();
    }
}

void AreaTree::turn(const std::string& key) {
    std::set<std::string, std::less<>>& keys = words_.empty() ? open_ : turned_;
    if (keys.erase(key) == 0) {
        keys.insert(key);
    }
    lay();
}

void AreaTree::select(std::optional<AreaId> area) {
    selected_ = area;
    if (area && place_ != nullptr) {
        const AreaBook& book = place_->world->areas;
        const auto reveal = [&](const std::string& key) {
            open_.insert(key);
            turned_.erase(key);
        };
        reveal(std::string(kWorld));
        for (auto above = book.at(*area).parent; above; above = book.at(*above).parent) {
            reveal("area " + book.at(*above).about.id);
        }
    }
    lay();
}

void AreaTree::put(std::optional<AreaId> area, const std::string& group, Type holds,
                   std::uint32_t thing) {
    std::vector<Group>& groups = contents_[area.value_or(world())].groups;
    auto found = std::ranges::find_if(
        groups, [&](const Group& each) { return each.title == group && each.holds == holds; });
    if (found == groups.end()) {
        found = groups.insert(groups.end(), {.title = group, .holds = holds, .things = {}});
    }
    found->things.push_back(thing);
}

void AreaTree::gather() {
    const WorldInfo& info = *place_->world;
    const AreaBook& book = info.areas;
    contents_.assign(book.all().size() + 1, {});
    if (book.empty()) {
        lay();
        return;
    }
    TextIndex titles;
    for (const stagekit::WorldSpot& spot : info.spots) {
        titles.add(spot.title + ' ' + spot.group);
    }
    titles.finish();
    for (const std::uint32_t at : words_.empty() ? everyOne(info.spots) : titles.find(words_)) {
        const stagekit::WorldSpot& spot = info.spots[at];
        if (!book.find(spot.id)) {
            put(book.of(spot.area, spot.position), spot.group, Type::Spot, at);
        }
    }
    if (markers_ != nullptr) {
        for (const MarkerId at : words_.empty() ? everyOne(*markers_) : markers_->search(words_)) {
            const stagekit::WorldMarker& marker = markers_->at(at);
            put(book.of(marker.area, marker.position), markers_->kind(markers_->kindOf(at)).title,
                Type::Marker, at);
        }
    }
    for (Contents& contents : contents_) {
        std::ranges::sort(contents.groups, {}, &Group::title);
    }
    for (std::uint32_t at = 0; at < contents_.size(); ++at) {
        std::size_t here = 0;
        for (const Group& group : contents_[at].groups) {
            here += group.things.size();
        }
        contents_[at].all += here;
        for (auto above = at < world() ? book.at(at).parent : std::nullopt; above;
             above = book.at(*above).parent) {
            contents_[*above].all += here;
        }
        contents_[world()].all += at < world() ? here : 0;
    }
    if (!words_.empty()) {
        showFound(book.search(words_));
    }
    lay();
}

void AreaTree::showFound(const std::vector<AreaId>& areas) {
    const AreaBook& book = place_->world->areas;
    for (AreaId at = 0; at < world(); ++at) {
        contents_[at].isShown = contents_[at].all > 0;
    }
    for (const AreaId area : areas) {
        for (std::optional<AreaId> at = area; at; at = book.at(*at).parent) {
            contents_[*at].isShown = true;
        }
    }
}

std::string AreaTree::keyOf(const Row& row) const {
    if (row.type == Type::World || row.id == world()) {
        return row.type == Type::Group ? "group world " + group(row).title : std::string(kWorld);
    }
    const std::string& id = place_->world->areas.at(row.id).about.id;
    return row.type == Type::Group ? "group " + id + ' ' + group(row).title : "area " + id;
}

std::size_t AreaTree::count(const Row& row) const {
    return row.type == Type::Group ? group(row).things.size() : contents_.at(row.id).all;
}

bool AreaTree::isOpen(const Row& row) const {
    if (words_.empty()) {
        return open_.contains(keyOf(row));
    }
    const bool opensItself = row.type != Type::Group || group(row).things.size() <= kOpenWhenFound;
    return opensItself != turned_.contains(keyOf(row));
}

void AreaTree::layInside(std::uint32_t at, const std::vector<AreaId>& below, unsigned depth) {
    const AreaBook& book = place_->world->areas;
    for (const AreaId area : below) {
        if (!contents_[area].isShown) {
            continue;
        }
        if (selected_ == area) {
            shown_ = rows_.size();
        }
        rows_.push_back({Type::Area, area, 0, depth});
        if (isOpen(rows_.back())) {
            layInside(area, book.at(area).below, depth + 1);
        }
    }
    const std::vector<Group>& groups = contents_[at].groups;
    for (std::uint32_t group = 0; group < groups.size(); ++group) {
        rows_.push_back({Type::Group, at, group, depth});
        if (!isOpen(rows_.back())) {
            continue;
        }
        for (const std::uint32_t thing : groups[group].things) {
            rows_.push_back({groups[group].holds, thing, group, depth + 1});
        }
    }
}

void AreaTree::lay() {
    rows_.clear();
    shown_.reset();
    ++revision_;
    if (place_ == nullptr || place_->world->areas.empty()) {
        return;
    }
    rows_.push_back({Type::World, world(), 0, 0});
    if (isOpen(rows_.back())) {
        layInside(world(), place_->world->areas.top(), 1);
    }
}

}  // namespace stageforge
