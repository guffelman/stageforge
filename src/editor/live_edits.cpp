#include "editor/live_edits.hpp"

#include <algorithm>
#include <utility>

#include "scene/place_edits.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kComparePause = 50ms;

}  // namespace

LiveEdits::Wishes LiveEdits::wishesOf(const Document& document) {
    const OpenPlace& place = *document.place();
    const Scene& original = document.original();
    const Scene& scene = document.scene();
    Wishes out;
    for (const auto& [id, object] : scene.objects()) {
        const Object* before = original.find(id);
        if (before == nullptr) {
            stagekit::PlacedObject added = placedFrom(object, place);
            added.id = addedName(document.addedPrefix(), id);
            std::string name = added.id;
            out.emplace(std::move(name), Wish{std::nullopt, std::move(added)});
        } else if (*before != object) {
            out.emplace(before->prop->id, Wish{*before->prop, placedFrom(object, place)});
        }
    }
    for (const auto& [id, object] : original.objects()) {
        if (scene.find(id) == nullptr) {
            out.emplace(object.prop->id, Wish{*object.prop, std::nullopt});
        }
    }
    return out;
}

void LiveEdits::launched(const Document& document) {
    base_.reset();
    if (document.place() != nullptr) {
        base_ = Base{document.addedPrefix(), wishesOf(document), true};
    }
}

void LiveEdits::stopped() {
    if (base_ && base_->isLaunched) {
        base_.reset();
    }
}

void LiveEdits::begin(const Document& document) {
    end();
    if (!base_ || base_->opening != document.addedPrefix()) {
        base_ = Base{document.addedPrefix(), wishesOf(document), false};
    }
    for (const auto& [name, wish] : base_->wishes) {
        entries_.emplace(name, Entry{.home = wish.home,
                                     .game = wish.now,
                                     .isNameless = !base_->isLaunched && !wish.home});
    }
}

void LiveEdits::end() {
    wanted_.clear();
    entries_.clear();
    tickets_.clear();
    compared_.reset();
    waiting_ = 0;
    refusal_.clear();
}

void LiveEdits::update(const Document& document) {
    const std::vector<EditResult> results = link_.takeResults();
    for (const EditResult& result : results) {
        hear(result);
    }
    const auto now = Clock::now();
    const bool isChanged =
        !compared_ || (compared_ != document.revision() && now - comparedAt_ >= kComparePause);
    if (isChanged) {
        compared_ = document.revision();
        comparedAt_ = now;
        wanted_ = wishesOf(document);
    }
    if (isChanged || !results.empty()) {
        sendAll();
    }
}

void LiveEdits::hear(const EditResult& result) {
    const auto named = tickets_.extract(result.ticket);
    if (!named) {
        return;
    }
    Entry& entry = entries_.at(named.mapped());
    const auto found = std::ranges::find(entry.sent, result.ticket, &Sent::ticket);
    if (result.refusal.empty()) {
        entry.game = std::move(found->state);
    } else {
        entry.refused = std::move(found->state);
        entry.refusal = result.refusal;
    }
    std::for_each(entry.sent.begin(), found,
                  [&](const Sent& older) { tickets_.erase(older.ticket); });
    entry.sent.erase(entry.sent.begin(), found + 1);
}

void LiveEdits::sendAll() {
    for (const auto& [name, wish] : wanted_) {
        entries_.try_emplace(name, Entry{.home = wish.home, .game = wish.home});
    }
    waiting_ = 0;
    refusal_.clear();
    for (auto& [name, entry] : entries_) {
        const auto wish = wanted_.find(name);
        const State& wanted = wish != wanted_.end() ? wish->second.now : entry.home;
        bring(name, entry, wanted);
        if (entry.expected() != wanted) {
            ++waiting_;
            if (entry.refused) {
                refusal_ = entry.refusal;
            }
        }
    }
    std::erase_if(entries_, [&](const auto& each) {
        const auto& [name, entry] = each;
        return entry.sent.empty() && entry.game == entry.home && !wanted_.contains(name);
    });
}

void LiveEdits::bring(const std::string& name, Entry& entry, const State& wanted) {
    const State& has = entry.expected();
    if (has == wanted) {
        entry.refused.reset();
        return;
    }
    if (entry.isNameless || !link_.can(stagekit::GameAbility::Edit) ||
        (entry.refused && *entry.refused == wanted)) {
        return;
    }
    const auto kind = !has      ? GameEdit::Kind::Add
                      : !wanted ? GameEdit::Kind::Remove
                                : GameEdit::Kind::Move;
    const unsigned ticket = link_.change({kind, wanted ? *wanted : *has});
    entry.refused.reset();
    entry.sent.push_back({ticket, wanted});
    tickets_.emplace(ticket, name);
}

}  // namespace stageforge
