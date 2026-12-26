#include "assets/edited_files.hpp"

#include <format>
#include <utility>

#include "assets/model_build.hpp"

namespace stageforge {

std::vector<stagekit::FileTime> fileTimes(const std::filesystem::path& root,
                                          const ModelEdit& edit) {
    std::vector<stagekit::FileTime> out;
    if (!edit.source.empty()) {
        out.push_back(stagekit::fileTime(root / edit.source));
    }
    for (const auto& [name, file] : edit.pictures) {
        out.push_back(stagekit::fileTime(root / file));
    }
    return out;
}

void EditedFiles::set(std::filesystem::path root, ModelEdits edits) {
    const std::scoped_lock lock(mutex_);
    wanted_ = Wanted{std::move(root), std::move(edits)};
}

std::optional<EditedFiles::Wanted> EditedFiles::take() {
    const std::scoped_lock lock(mutex_);
    return std::exchange(wanted_, std::nullopt);
}

std::vector<EditedFile> EditedFiles::apply(stagekit::GameData& game, const Report& report) {
    const auto wanted = take();
    if (!wanted) {
        return {};
    }
    std::vector<EditedFile> out;
    const bool moved = std::exchange(root_, wanted->root) != wanted->root;
    std::erase_if(applied_, [&](const auto& entry) {
        const GameFile& file = entry.first;
        if (!moved && wanted->edits.contains(file)) {
            return false;
        }
        game.restoreFile(file.archive, nameOf(file));
        out.push_back({file, std::nullopt});
        return true;
    });
    for (const auto& [file, edit] : wanted->edits) {
        Applied next{edit, fileTimes(root_, edit)};
        if (const auto found = applied_.find(file);
            found != applied_.end() && found->second == next) {
            continue;
        }
        applied_[file] = std::move(next);
        try {
            stagekit::Bytes data = buildFile(game, file, edit, root_);
            game.replaceFile(file.archive, nameOf(file), data);
            out.push_back({file, std::move(data)});
        } catch (const std::exception& error) {
            report(std::format("{}: {}", stemOf(file), error.what()));
            out.push_back({file, std::nullopt});
        }
    }
    return out;
}

}  // namespace stageforge
