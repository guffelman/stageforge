#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "stagekit/plugin/worlds.hpp"
#include "world/errands.hpp"
#include "world/text_index.hpp"

namespace stageforge {

using EntryId = std::uint32_t;

struct AssetQuery {
    std::string words;
    std::string kind;
    std::string area;
    std::string tag;
    bool operator==(const AssetQuery&) const = default;
};

class AssetIndex {
public:
    struct Entry {
        std::string_view id;
        std::string_view title;
        std::string_view kind;
        std::string_view area;
        std::vector<std::string_view> tags;
        stagekit::Vec3 size;
        bool readable = false;
    };
    struct Facet {
        std::string name;
        std::vector<EntryId> entries;
    };
    struct Facets {
        std::vector<Facet> kinds;
        std::vector<Facet> areas;
        std::vector<Facet> tags;
    };

    explicit AssetIndex(std::vector<stagekit::ModelEntry> entries);

    [[nodiscard]] std::size_t size() const { return slots_.size(); }
    [[nodiscard]] Entry at(EntryId entry) const;
    [[nodiscard]] std::optional<EntryId> find(std::string_view id) const;
    [[nodiscard]] std::vector<EntryId> search(const AssetQuery& query) const;
    [[nodiscard]] const Facets& facets() const { return facets_; }
    [[nodiscard]] std::size_t bytes() const;

private:
    struct Slot {
        std::uint32_t text = 0;
        std::uint16_t idSize = 0;
        std::uint16_t titleSize = 0;
        std::uint32_t area = 0;
        std::uint32_t firstTag = 0;
        std::uint16_t tagCount = 0;
        std::uint16_t kind = 0;
        stagekit::Vec3 size;
        bool readable = false;
    };

    [[nodiscard]] std::string_view idOf(EntryId entry) const {
        return std::string_view(text_).substr(slots_[entry].text, slots_[entry].idSize);
    }

    std::string text_;
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> tags_;
    std::vector<EntryId> byId_;
    Facets facets_;
    TextIndex words_;
};

class WorldCatalogue {
public:
    explicit WorldCatalogue(IErrands& errands) : errands_(errands) {}

    void open(std::vector<stagekit::ModelKind> kinds);
    void close();

    [[nodiscard]] const std::shared_ptr<const AssetIndex>& index() const { return index_; }
    [[nodiscard]] const std::vector<stagekit::ModelKind>& kinds() const { return kinds_; }
    [[nodiscard]] const stagekit::ModelKind* kindOf(std::string_view model) const;
    [[nodiscard]] std::string_view titleOf(std::string_view model) const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    IErrands& errands_;
    std::vector<stagekit::ModelKind> kinds_;
    std::shared_ptr<const AssetIndex> index_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
