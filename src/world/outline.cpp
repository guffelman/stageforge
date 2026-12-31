#include "world/outline.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <unordered_map>
#include <utility>

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kBetween = 500ms;
constexpr std::string_view kNoKind = "Other";

struct Near {
    std::shared_ptr<const RegionBlock> block;
    std::vector<std::uint32_t> shown;
};

std::vector<std::string> wordsIn(std::string_view text) {
    std::vector<std::string> out;
    bool isInside = false;
    for (const char letter : text) {
        if (std::isspace(static_cast<unsigned char>(letter)) != 0) {
            isInside = false;
            continue;
        }
        if (!std::exchange(isInside, true)) {
            out.emplace_back();
        }
        out.back() += static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
    return out;
}

bool matches(const std::vector<std::string>& words, std::initializer_list<std::string_view> texts) {
    std::string all;
    for (const std::string_view text : texts) {
        for (const char letter : text) {
            all += static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        all += ' ';
    }
    return std::ranges::all_of(
        words, [&](const std::string& word) { return all.find(word) != std::string::npos; });
}

class Sorter {
public:
    Sorter(const AssetIndex* index, const std::vector<stagekit::ModelKind>& kinds,
           std::string words)
        : index_(index), kinds_(kinds), words_(wordsIn(words)) {}

    void add(const Near& near, const CameraView& camera) {
        const RegionBlock& block = *near.block;
        out_.blocks.push_back(near.block);
        for (const std::uint32_t at : near.shown) {
            const RegionBlock::Spot& spot = block.spots[at];
            if (!camera.sees(spot.middle, spot.radius)) {
                continue;
            }
            const stagekit::PlacedObject& object = block.objects[at];
            const About& about = aboutOf(object.model);
            if (!words_.empty() &&
                !matches(words_, {about.title, object.model, object.id, object.whole})) {
                continue;
            }
            const float distance = stagekit::length(spot.middle - camera.eye) - spot.radius;
            place(object, {block.region, at}, about, spot.radius, distance);
        }
    }

    Outline::Found finish() {
        for (Draft& draft : drafts_) {
            Outline::Group& group = groupFor(draft.kind);
            group.pieces += draft.item.pieces.size();
            out_.objects += draft.item.pieces.size();
            group.items.push_back(std::move(draft.item));
        }
        for (Outline::Group& group : out_.groups) {
            std::ranges::sort(group.items, {}, &Outline::Item::distance);
        }
        std::ranges::sort(out_.groups, {}, [&](const Outline::Group& group) {
            const auto known = std::ranges::find(kinds_, group.kind, &stagekit::ModelKind::id);
            return known - kinds_.begin();
        });
        return std::move(out_);
    }

private:
    struct About {
        std::string_view title;
        std::string kind;
    };
    struct Draft {
        Outline::Item item;
        std::string kind;
        float radius = -1;
    };

    const About& aboutOf(const std::string& model) {
        const auto [found, isNew] = models_.try_emplace(model);
        if (isNew) {
            found->second = {found->first, std::string(kNoKind)};
            if (const auto entry = index_ != nullptr ? index_->find(model) : std::nullopt) {
                const AssetIndex::Entry about = index_->at(*entry);
                found->second = {about.title, std::string(about.kind)};
            }
        }
        return found->second;
    }

    void place(const stagekit::PlacedObject& object, const StockRef& ref, const About& about,
               float radius, float distance) {
        std::size_t at = drafts_.size();
        if (!object.whole.empty()) {
            at = wholes_.try_emplace(object.whole, at).first->second;
        }
        if (at == drafts_.size()) {
            drafts_.push_back({{object.whole, {}, distance}, about.kind});
        }
        Draft& draft = drafts_[at];
        draft.item.distance = std::min(draft.item.distance, distance);
        if (radius > draft.radius) {
            draft.radius = radius;
            draft.kind = about.kind;
            draft.item.pieces.insert(draft.item.pieces.begin(), ref);
        } else {
            draft.item.pieces.push_back(ref);
        }
    }

    Outline::Group& groupFor(const std::string& kind) {
        const auto [found, isNew] = groups_.try_emplace(kind, out_.groups.size());
        if (isNew) {
            out_.groups.push_back({.kind = kind, .items = {}});
        }
        return out_.groups[found->second];
    }

    const AssetIndex* index_;
    const std::vector<stagekit::ModelKind>& kinds_;
    std::vector<std::string> words_;
    Outline::Found out_;
    std::vector<Draft> drafts_;
    std::unordered_map<std::string, About> models_;
    std::unordered_map<std::string_view, std::size_t> wholes_;
    std::unordered_map<std::string, std::size_t> groups_;
};

}  // namespace

std::string sharedTitle(std::span<const std::string_view> titles) {
    if (titles.empty()) {
        return {};
    }
    std::string_view shared = titles.front();
    for (const std::string_view title : titles) {
        const auto differs = std::ranges::mismatch(shared, title);
        const auto same = static_cast<std::size_t>(differs.in1 - shared.begin());
        const bool endsWord = (same == shared.size() || shared[same] == ' ') &&
                              (same == title.size() || title[same] == ' ');
        const std::size_t space = shared.substr(0, same).rfind(' ');
        shared = shared.substr(0, endsWord ? same : space == std::string_view::npos ? 0 : space);
    }
    return std::string(shared);
}

void Outline::close() {
    target_.reset();
    revealed_.reset();
    found_ = std::make_shared<const Found>();
    lines_.clear();
    words_.clear();
    running_ = false;
    fresh_ = false;
    ++revision_;
}

const stagekit::PlacedObject& Outline::object(const StockRef& piece) const {
    const auto block = std::ranges::lower_bound(found_->blocks, piece.region, {},
                                                [](const auto& each) { return each->region; });
    return (*block)->objects[piece.index];
}

void Outline::watch(const CameraView& camera) {
    const bool isSame = fresh_ && eye_ == camera.eye && projection_ == camera.projection &&
                        worldSeen_ == world_.revision();
    if (isSame || running_ || !world_.isOpen() || Clock::now() < next_) {
        return;
    }
    gather(camera);
}

void Outline::gather(const CameraView& camera) {
    fresh_ = true;
    running_ = true;
    eye_ = camera.eye;
    projection_ = camera.projection;
    worldSeen_ = world_.revision();
    std::vector<Near> near;
    for (const RegionId id : world_.active()) {
        const WorldStream::Region& region = world_.at(id);
        if (!world_.mayShow(region)) {
            continue;
        }
        Near& here = near.emplace_back(Near{region.block, {}});
        for (std::uint32_t at = 0; at < region.block->spots.size(); ++at) {
            if (world_.isShown(region, at) && !world_.isRemoved(region, at)) {
                here.shown.push_back(at);
            }
        }
    }
    errands_.later([this, camera, near = std::move(near), index = catalogue_.index(),
                    kinds = catalogue_.kinds(),
                    words = words_](const stagekit::IWorlds&) mutable -> Finish {
        std::ranges::sort(near, {}, [](const Near& each) { return each.block->region; });
        Sorter sorter(index.get(), kinds, words);
        for (const Near& each : near) {
            sorter.add(each, camera);
        }
        auto found = std::make_shared<const Found>(sorter.finish());
        return [this, found = std::move(found)] {
            running_ = false;
            next_ = Clock::now() + kBetween;
            found_ = found;
            ++revision_;
        };
    });
}

void Outline::search(const std::string& words, std::size_t changes) {
    if (words != words_) {
        words_ = words;
        fresh_ = false;
        next_ = {};
    }
    changes_ = changes;
    lay();
}

void Outline::turn(const std::string& key) {
    if (open_.erase(key) == 0) {
        open_.insert(key);
    }
    ++revision_;
}

void Outline::reveal(const StockRef& ref, bool asWhole) {
    target_ = Target{ref, asWhole};
    revealed_.reset();
    ++revision_;
}

void Outline::openTarget() {
    if (!target_) {
        return;
    }
    for (const Group& group : found_->groups) {
        for (const Item& item : group.items) {
            if (std::ranges::find(item.pieces, target_->ref) == item.pieces.end()) {
                continue;
            }
            open_.insert(keyOf(group));
            if (!target_->asWhole && item.pieces.size() > 1) {
                open_.insert(keyOf(item));
            }
            return;
        }
    }
}

std::string Outline::keyOf(const Item& item) {
    const StockRef& piece = item.pieces.front();
    return item.whole.empty() ? std::format("one {} {}", piece.region, piece.index)
                              : "whole " + item.whole;
}

std::string Outline::wholeTitle(const Item& item) const {
    std::vector<std::string_view> titles;
    for (const StockRef& piece : item.pieces) {
        titles.push_back(catalogue_.titleOf(object(piece).model));
    }
    return sharedTitle(titles);
}

void Outline::lay() {
    lines_.clear();
    openTarget();
    const auto isTarget = [&](const StockRef& ref) { return target_ && target_->ref == ref; };
    const auto addLine = [&](const Line& line, bool isShown) {
        if (isShown) {
            revealed_ = lines_.size();
            target_.reset();
        }
        lines_.push_back(line);
    };
    if (changes_ > 0) {
        lines_.push_back({Type::Changes});
        for (std::uint32_t at = 0; at < changes_ && isOpen(std::string(kChanges)); ++at) {
            lines_.push_back({Type::Change, 0, at});
        }
    }
    const bool opensAll = !words_.empty();
    for (std::uint32_t group = 0; group < found_->groups.size(); ++group) {
        const Group& kind = found_->groups[group];
        lines_.push_back({Type::Group, group});
        if (!opensAll && !isOpen(keyOf(kind))) {
            continue;
        }
        for (std::uint32_t item = 0; item < kind.items.size(); ++item) {
            const Item& thing = kind.items[item];
            const bool isSplit = thing.pieces.size() > 1 && isOpen(keyOf(thing));
            const bool asPiece = isSplit && target_ && !target_->asWhole;
            addLine({Type::Item, group, item},
                    !asPiece && std::ranges::any_of(thing.pieces, isTarget));
            if (!isSplit) {
                continue;
            }
            for (std::uint32_t piece = 0; piece < thing.pieces.size(); ++piece) {
                addLine({Type::Piece, group, item, piece}, isTarget(thing.pieces[piece]));
            }
        }
    }
}

}  // namespace stageforge
