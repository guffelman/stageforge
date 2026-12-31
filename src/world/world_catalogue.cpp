#include "world/world_catalogue.hpp"

#include <algorithm>
#include <limits>
#include <numeric>
#include <span>
#include <unordered_map>
#include <utility>

namespace stageforge {
namespace {

using Facets = AssetIndex::Facets;
using Facet = AssetIndex::Facet;

class FacetBuilder {
public:
    explicit FacetBuilder(std::vector<Facet>& out) : out_(out) {}

    std::uint32_t add(const std::string& name, EntryId entry) {
        const auto [found, isNew] =
            known_.try_emplace(name, static_cast<std::uint32_t>(out_.size()));
        if (isNew) {
            out_.push_back({name, {}});
        }
        std::vector<EntryId>& entries = out_[found->second].entries;
        if (entries.empty() || entries.back() != entry) {
            entries.push_back(entry);
        }
        return found->second;
    }

private:
    std::vector<Facet>& out_;
    std::unordered_map<std::string, std::uint32_t> known_;
};

std::string_view cut(std::string_view text) {
    return text.substr(0, std::numeric_limits<std::uint16_t>::max());
}

const Facet* findFacet(const std::vector<Facet>& facets, const std::string& name) {
    const auto found = std::ranges::find(facets, name, &Facet::name);
    return found != facets.end() ? &*found : nullptr;
}

}  // namespace

AssetIndex::AssetIndex(std::vector<stagekit::ModelEntry> entries) {
    FacetBuilder kinds(facets_.kinds);
    FacetBuilder areas(facets_.areas);
    FacetBuilder tags(facets_.tags);
    slots_.reserve(entries.size());
    for (EntryId at = 0; at < entries.size(); ++at) {
        const stagekit::ModelEntry& entry = entries[at];
        const std::string_view id = cut(entry.id);
        const std::string_view title = cut(entry.title.empty() ? entry.id : entry.title);
        Slot slot{.text = static_cast<std::uint32_t>(text_.size()),
                  .idSize = static_cast<std::uint16_t>(id.size()),
                  .titleSize = static_cast<std::uint16_t>(title.size()),
                  .area = areas.add(entry.area, at),
                  .firstTag = static_cast<std::uint32_t>(tags_.size()),
                  .tagCount = static_cast<std::uint16_t>(entry.tags.size()),
                  .kind = static_cast<std::uint16_t>(kinds.add(entry.kind, at)),
                  .size = entry.size,
                  .readable = entry.readable};
        for (const std::string& tag : entry.tags) {
            tags_.push_back(tags.add(tag, at));
        }
        text_ += id;
        text_ += title;
        slots_.push_back(slot);
        words_.add(id == title ? std::string(title) : std::string(title) + ' ' + std::string(id));
    }
    text_.shrink_to_fit();
    words_.finish();
    byId_.resize(slots_.size());
    std::iota(byId_.begin(), byId_.end(), 0);
    std::ranges::sort(byId_, {}, [&](EntryId entry) { return idOf(entry); });
}

AssetIndex::Entry AssetIndex::at(EntryId entry) const {
    const Slot& slot = slots_[entry];
    const std::string_view text = text_;
    Entry out{.id = idOf(entry),
              .title = text.substr(slot.text + slot.idSize, slot.titleSize),
              .kind = facets_.kinds[slot.kind].name,
              .area = facets_.areas[slot.area].name,
              .tags = {},
              .size = slot.size,
              .readable = slot.readable};
    for (const std::uint32_t tag : std::span(tags_).subspan(slot.firstTag, slot.tagCount)) {
        out.tags.push_back(facets_.tags[tag].name);
    }
    return out;
}

std::optional<EntryId> AssetIndex::find(std::string_view id) const {
    const auto found =
        std::ranges::lower_bound(byId_, id, {}, [&](EntryId entry) { return idOf(entry); });
    return found != byId_.end() && idOf(*found) == id ? std::optional(*found) : std::nullopt;
}

std::vector<EntryId> AssetIndex::search(const AssetQuery& query) const {
    std::vector<EntryId> chosen;
    bool isChosen = false;
    for (const auto& [facets, name] :
         {std::pair(&facets_.kinds, &query.kind), std::pair(&facets_.areas, &query.area),
          std::pair(&facets_.tags, &query.tag)}) {
        if (name->empty()) {
            continue;
        }
        const Facet* facet = findFacet(*facets, *name);
        if (facet == nullptr) {
            return {};
        }
        chosen = isChosen ? common(chosen, facet->entries) : facet->entries;
        isChosen = true;
    }
    if (isChosen && query.words.empty()) {
        return chosen;
    }
    std::vector<EntryId> found = words_.find(query.words);
    if (isChosen) {
        std::erase_if(found,
                      [&](EntryId entry) { return !std::ranges::binary_search(chosen, entry); });
    }
    return found;
}

std::size_t AssetIndex::bytes() const {
    std::size_t out = text_.capacity() + slots_.capacity() * sizeof(Slot) +
                      (tags_.capacity() + byId_.capacity()) * sizeof(std::uint32_t) +
                      words_.bytes();
    for (const auto* facets : {&facets_.kinds, &facets_.areas, &facets_.tags}) {
        for (const Facet& facet : *facets) {
            out += facet.entries.capacity() * sizeof(EntryId);
        }
    }
    return out;
}

void WorldCatalogue::open(std::vector<stagekit::ModelKind> kinds) {
    kinds_ = std::move(kinds);
    ++revision_;
    errands_.later([this](const stagekit::IWorlds& worlds) -> Finish {
        auto index = std::make_shared<const AssetIndex>(worlds.catalogue());
        return [this, index = std::move(index)] {
            index_ = index;
            ++revision_;
        };
    });
}

void WorldCatalogue::close() {
    kinds_.clear();
    index_.reset();
    ++revision_;
}

const stagekit::ModelKind* WorldCatalogue::kindOf(std::string_view model) const {
    const auto entry = index_ != nullptr ? index_->find(model) : std::nullopt;
    if (!entry) {
        return nullptr;
    }
    const auto found = std::ranges::find(kinds_, index_->at(*entry).kind, &stagekit::ModelKind::id);
    return found != kinds_.end() ? &*found : nullptr;
}

std::string_view WorldCatalogue::titleOf(std::string_view model) const {
    const auto entry = index_ != nullptr ? index_->find(model) : std::nullopt;
    return entry ? index_->at(*entry).title : model;
}

}  // namespace stageforge
