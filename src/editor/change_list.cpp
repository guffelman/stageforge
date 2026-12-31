#include "editor/change_list.hpp"

#include <algorithm>
#include <cctype>
#include <ranges>

#include "editor/document.hpp"

namespace stageforge {
namespace {

std::string lowered(std::string_view text) {
    std::string out;
    for (const char letter : text) {
        out += static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }
    return out;
}

}  // namespace

void ChangeList::update(const Document& document) {
    if (document.previewing() || seen_ == document.revision()) {
        return;
    }
    seen_ = document.revision();
    entries_.clear();
    const Scene& original = document.original();
    for (const auto& [id, object] : document.scene().objects()) {
        const Object* before = original.find(id);
        if (before == nullptr) {
            entries_.push_back({id, Kind::Added});
        } else if (*before != object) {
            entries_.push_back({id, Kind::Changed});
        }
    }
    for (const ObjectId id : std::views::keys(original.objects())) {
        if (document.scene().find(id) == nullptr) {
            entries_.push_back({id, Kind::Removed});
        }
    }
    ++revision_;
}

std::size_t ChangeList::count(Kind kind) const {
    return static_cast<std::size_t>(std::ranges::count(entries_, kind, &Entry::kind));
}

const Object& ChangeList::objectOf(const Document& document, const Entry& entry) {
    return *(entry.kind == Kind::Removed ? document.original() : document.scene()).find(entry.id);
}

std::vector<std::uint32_t> ChangeList::search(const Document& document,
                                              const std::string& words) const {
    std::vector<std::uint32_t> out;
    const std::string wanted = lowered(words);
    for (std::uint32_t at = 0; at < entries_.size(); ++at) {
        const Object& object = objectOf(document, entries_[at]);
        if (wanted.empty() || lowered(object.model).find(wanted) != std::string::npos ||
            (object.prop && lowered(object.prop->id).find(wanted) != std::string::npos)) {
            out.push_back(at);
        }
    }
    return out;
}

}  // namespace stageforge
