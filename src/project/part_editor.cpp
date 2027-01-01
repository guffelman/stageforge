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
        writer()(root_);
        saved_ = held_;
    }
}

Writer PartEditor::writer() const {
    return [&part = part_, held = held_](const std::filesystem::path& root) {
        writePart(part, root, held);
    };
}

void PartEditor::edit(json held) {
    part_.check(held);
    held_ = std::move(held);
    ++revision_;
}

void PartEditor::editSaved(const std::function<void(json& held)>& change) {
    json saved = saved_;
    change(saved);
    if (saved != saved_) {
        writePart(part_, root_, saved);
        saved_ = std::move(saved);
    }
    json held = held_;
    change(held);
    if (held != held_) {
        edit(std::move(held));
    }
}

std::string PartEditor::file() const { return part_.isEmpty(held_) ? "" : held_.dump(2) + "\n"; }

}  // namespace stageforge
