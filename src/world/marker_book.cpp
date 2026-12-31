#include "world/marker_book.hpp"

#include <algorithm>
#include <exception>
#include <format>
#include <utility>

#include "world/world_info.hpp"

namespace stageforge {
namespace {

bool overlaps(const MapBox& a, const MapBox& b) {
    return a.west <= b.east && b.west <= a.east && a.north <= b.south && b.north <= a.south;
}

bool holds(const MapBox& box, const stagekit::Vec3& at) {
    return overlaps(box, {at.x, at.z, at.x, at.z});
}

}  // namespace

void MarkerBook::open(const std::shared_ptr<const OpenPlace>& place) {
    close();
    if (!place->world->hasMarkers) {
        return;
    }
    isReading_ = true;
    errands_.whenIdle([this](const stagekit::IWorlds& worlds) -> Finish {
        std::shared_ptr<const MarkerList> list;
        std::string problem;
        try {
            const stagekit::IWorldMarkers& source = *worlds.markers();
            list = std::make_shared<const MarkerList>(source.kinds(), source.markers());
            if (list->leftOut() > 0) {
                problem =
                    std::format("{} markers have no known kind or no position", list->leftOut());
            }
        } catch (const std::exception& error) {
            problem = error.what();
        }
        return [this, list = std::move(list), problem = std::move(problem)]() mutable {
            receive(std::move(list), std::move(problem));
        };
    });
}

void MarkerBook::receive(std::shared_ptr<const MarkerList> list, std::string problem) {
    isReading_ = false;
    list_ = std::move(list);
    problem_ = std::move(problem);
    if (list_ != nullptr) {
        for (const stagekit::MarkerKind& kind : list_->kinds()) {
            on_.push_back(!kind.startsHidden);
        }
    }
    regroup();
}

void MarkerBook::close() {
    list_.reset();
    on_.clear();
    groups_ = {};
    box_.reset();
    selected_.reset();
    problem_.clear();
    isReading_ = false;
    ++revision_;
    ++mapRevision_;
}

void MarkerBook::regroup() {
    groups_ = list_ != nullptr ? MarkerGroups(list_, on_) : MarkerGroups();
    ++revision_;
    ++mapRevision_;
}

void MarkerBook::turn(const std::vector<std::size_t>& kinds, bool on) {
    for (const std::size_t kind : kinds) {
        on_.at(kind) = on;
    }
    regroup();
}

void MarkerBook::look(const MapBox& box, float metersApart) {
    if (box_ != box || metersApart_ != metersApart) {
        box_ = box;
        metersApart_ = metersApart;
        ++mapRevision_;
    }
}

void MarkerBook::hide() {
    if (box_) {
        box_.reset();
        ++mapRevision_;
    }
}

void MarkerBook::select(std::optional<MarkerId> marker) {
    if (selected_ != marker) {
        selected_ = marker;
        ++revision_;
        ++mapRevision_;
    }
}

std::vector<MarkerGroup> MarkerBook::onMap() {
    std::vector<MarkerGroup> out;
    if (list_ != nullptr && box_) {
        std::ranges::copy_if(groups_.apart(metersApart_), std::back_inserter(out),
                             [&](const MarkerGroup& group) {
                                 return holds(*box_, list_->at(group.marker).position);
                             });
    }
    return out;
}

std::vector<MarkerId> MarkerBook::near(const stagekit::Vec3& eye, float reach) const {
    std::vector<std::pair<float, MarkerId>> found;
    for (MarkerId marker = 0; list_ != nullptr && marker < list_->size(); ++marker) {
        const float away = stagekit::length(list_->at(marker).position - eye);
        if (away <= reach && on_[list_->kindOf(marker)]) {
            found.emplace_back(away, marker);
        }
    }
    std::ranges::sort(found);
    std::vector<MarkerId> out(found.size());
    std::ranges::transform(found, out.begin(), &std::pair<float, MarkerId>::second);
    return out;
}

std::vector<MarkerId> MarkerBook::search(const MarkerQuery& query) const {
    if (list_ == nullptr) {
        return {};
    }
    std::vector<MarkerId> out = list_->search(query.words);
    std::erase_if(out, [&](MarkerId marker) {
        const std::size_t kind = list_->kindOf(marker);
        return (!query.includesHidden && !on_[kind]) || (query.kind && *query.kind != kind) ||
               (query.group && *query.group != list_->kind(kind).group) ||
               (query.within && !holds(*query.within, list_->at(marker).position));
    });
    return out;
}

std::vector<std::size_t> MarkerBook::countPerKind(const std::string& words) const {
    std::vector<std::size_t> out(on_.size());
    if (list_ != nullptr) {
        for (const MarkerId marker : list_->search(words)) {
            ++out[list_->kindOf(marker)];
        }
    }
    return out;
}

}  // namespace stageforge
