#include "project/part_editor.hpp"

#include <utility>

namespace stageforge {

using nlohmann::json;

void PartEditor::setProject(const std::filesystem::path& root, json held) {
    root_ = root;
    held_ = std::move(held);
    saved_ = held_;
    ++revision_;
}

void PartEditor::save() {
    if (unsaved()) {
        writePart(part_, root_, held_);
        saved_ = held_;
    }
}

void PartEditor::edit(json held) {
    part_.check(held);
    held_ = std::move(held);
    ++revision_;
}

std::string PartEditor::file() const { return part_.isEmpty(held_) ? "" : held_.dump(2) + "\n"; }

}  // namespace stageforge
