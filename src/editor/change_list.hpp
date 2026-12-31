#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "scene/level.hpp"

namespace stageforge {

class Document;

class ChangeList {
public:
    enum class Kind : std::uint8_t { Added, Changed, Removed };
    struct Entry {
        ObjectId id = 0;
        Kind kind = Kind::Added;
    };

    void update(const Document& document);

    [[nodiscard]] const std::vector<Entry>& entries() const { return entries_; }
    [[nodiscard]] std::size_t count(Kind kind) const;
    [[nodiscard]] std::vector<std::uint32_t> search(const Document& document,
                                                    const std::string& words) const;
    [[nodiscard]] static const Object& objectOf(const Document& document, const Entry& entry);
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    std::vector<Entry> entries_;
    std::optional<unsigned> seen_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
