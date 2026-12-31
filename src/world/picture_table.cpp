#include "world/picture_table.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <iterator>
#include <utility>

namespace stageforge {
namespace {

constexpr int kFirst = 64;
constexpr int kLikely = 1024;

std::size_t withLevels(std::size_t bytes) { return bytes * 4 / 3; }

int sizeAbove(float pixels) {
    return static_cast<int>(
        std::bit_ceil(static_cast<unsigned>(std::ceil(std::fmax(pixels, kFirst)))));
}

}  // namespace

PictureId PictureTable::hold(const std::string& key, bool isExact, ModelId user) {
    const auto [found, isNew] =
        ids_.try_emplace({key, isExact}, static_cast<PictureId>(pictures_.size()));
    if (isNew) {
        if (free_.empty()) {
            pictures_.emplace_back();
        } else {
            found->second = free_.back();
            free_.pop_back();
        }
        pictures_[found->second] = {.key = key, .isExact = isExact};
    }
    pictures_[found->second].users.push_back(user);
    return found->second;
}

void PictureTable::release(PictureId id, ModelId user) {
    Picture& picture = pictures_[id];
    const auto found = std::ranges::find(picture.users, user);
    std::iter_swap(found, std::prev(picture.users.end()));
    picture.users.pop_back();
    if (picture.users.empty()) {
        bytes_ -= picture.bytes;
        ids_.erase({picture.key, picture.isExact});
        picture = {};
        free_.push_back(id);
    }
}

std::vector<ModelId> PictureTable::receive(const PictureRead& read) {
    const auto found = ids_.find({read.order.key, read.order.isExact});
    if (found == ids_.end()) {
        return {};
    }
    Picture& picture = pictures_[found->second];
    if (read.picture != nullptr) {
        bytes_ -= picture.bytes;
        picture.bytes = bytesOf(*read.picture);
        bytes_ += picture.bytes;
        picture.held = std::max(read.picture->width, read.picture->height);
    }
    picture.answered = read.order.mostPixels == 0 ? kMostPixels : read.order.mostPixels;
    const bool isAll = read.picture == nullptr || 2 * picture.held <= picture.answered;
    if (isAll && picture.held > 0) {
        picture.answered = sizeAbove(static_cast<float>(picture.held));
    }
    picture.isWhole = picture.isWhole || isAll;
    if (picture.answered >= picture.largest) {
        picture.largest = picture.answered;
        picture.largestBytes = picture.bytes;
    }
    isStale_ = isStale_ || (!picture.isExact && picture.answered != picture.planned);
    return std::exchange(picture.isShown, true) ? std::vector<ModelId>() : picture.users;
}

void PictureTable::need(PictureId id, float span, float pixel, float rank) {
    Picture& picture = pictures_[id];
    const int wanted = span < pixel * static_cast<float>(most_) ? sizeAbove(span / pixel) : most_;
    const bool isFirst = std::exchange(picture.needed, now_) != now_;
    picture.wanted = isFirst ? wanted : std::max(picture.wanted, wanted);
    picture.rank = isFirst ? rank : std::fmin(picture.rank, rank);
}

std::size_t PictureTable::sizeAt(const Picture& picture, int pixels) {
    if (picture.isExact || pixels == picture.answered) {
        return picture.bytes;
    }
    const int likely = std::min(pixels, std::max(picture.largest, kLikely));
    if (picture.largest == 0) {
        return withLevels(static_cast<std::size_t>(likely) * static_cast<std::size_t>(likely));
    }
    const double share = static_cast<double>(likely) / picture.largest;
    return static_cast<std::size_t>(static_cast<double>(picture.largestBytes) * share * share);
}

std::size_t PictureTable::wantedBytes(const Picture& picture) const {
    return sizeAt(picture, picture.needed == now_ ? picture.wanted : kFirst);
}

std::size_t PictureTable::demandOfOne(PictureId picture) const {
    const Picture& at = pictures_[picture];
    return at.users.size() == 1 ? wantedBytes(at) : 0;
}

std::size_t PictureTable::demand() const {
    std::size_t out = 0;
    for (const Picture& picture : pictures_) {
        if (!picture.users.empty()) {
            out += wantedBytes(picture);
        }
    }
    return out;
}

std::vector<PictureId> PictureTable::farthestFirst() const {
    std::vector<std::pair<float, PictureId>> order;
    for (PictureId id = 0; id < pictures_.size(); ++id) {
        const Picture& picture = pictures_[id];
        if (!picture.users.empty()) {
            order.emplace_back(picture.needed == now_ ? picture.rank : Picture{}.rank, id);
        }
    }
    std::ranges::sort(order, std::ranges::greater());
    std::vector<PictureId> out;
    out.reserve(order.size());
    std::ranges::transform(order, std::back_inserter(out), &std::pair<float, PictureId>::second);
    return out;
}

void PictureTable::fit(const std::vector<PictureId>& farthestFirst, std::size_t room) {
    std::size_t used = 0;
    for (const PictureId id : farthestFirst) {
        used += sizeAt(pictures_[id], pictures_[id].planned);
    }
    const auto lower = [&](Picture& picture, int pixels) {
        used -= sizeAt(picture, picture.planned);
        picture.planned = pixels;
        used += sizeAt(picture, picture.planned);
    };
    for (const PictureId id : farthestFirst) {
        if (used <= room) {
            return;
        }
        lower(pictures_[id], pictures_[id].wanted);
    }
    for (const PictureId id : farthestFirst) {
        Picture& picture = pictures_[id];
        while (used > room && picture.planned > kFirst && !picture.isExact) {
            lower(picture, picture.planned / 2);
            isSqueezed_ = true;
        }
    }
}

std::vector<PictureOrder> PictureTable::plan(std::size_t room) {
    isStale_ = false;
    isSqueezed_ = false;
    const std::vector<PictureId> order = farthestFirst();
    for (const PictureId id : order) {
        Picture& picture = pictures_[id];
        if (picture.needed != now_) {
            picture.wanted = kFirst;
        }
        if (picture.isWhole) {
            picture.wanted = std::min(picture.wanted, picture.largest);
        }
        picture.planned = std::max(picture.wanted, picture.answered);
    }
    fit(order, room);
    std::vector<PictureOrder> first;
    std::vector<PictureOrder> better;
    for (auto at = order.rbegin(); at != order.rend(); ++at) {
        const Picture& picture = pictures_[*at];
        if (!picture.isShown) {
            first.push_back({picture.key, picture.isExact ? 0 : kFirst, picture.isExact});
        } else if (!picture.isExact && picture.held > 0 && picture.planned != picture.answered) {
            better.push_back({picture.key, picture.planned, false});
        }
    }
    waiting_ = first.size() + better.size();
    std::ranges::move(better, std::back_inserter(first));
    return first;
}

}  // namespace stageforge
