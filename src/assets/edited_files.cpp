#include "assets/edited_files.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <ranges>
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

void EditedFiles::set(std::filesystem::path root, ModelEdits edits, unsigned request) {
    const std::scoped_lock lock(mutex_);
    std::set<GameFile> dropped = wanted_ ? std::move(wanted_->dropped) : std::set<GameFile>{};
    std::ranges::copy_if(asked_, std::inserter(dropped, dropped.end()),
                         [&](const GameFile& file) { return !edits.contains(file); });
    const auto files = std::views::keys(edits);
    asked_ = {files.begin(), files.end()};
    wanted_ = Wanted{std::move(root), std::move(edits), std::move(dropped), request};
}

std::optional<EditedFiles::Wanted> EditedFiles::take() {
    const std::scoped_lock lock(mutex_);
    return std::exchange(wanted_, std::nullopt);
}

void EditedFiles::startAgain() {
    ModelEdits edits;
    for (auto& [file, applied] : std::exchange(applied_, {})) {
        edits.emplace(file, std::move(applied.edit));
    }
    const std::scoped_lock lock(mutex_);
    if (!wanted_) {
        wanted_ = Wanted{root_, std::move(edits), {}, request_};
    }
}

EditedFilesMade EditedFiles::apply(stagekit::GameData& game, const Report& report) {
    const auto wanted = take();
    if (!wanted) {
        return {};
    }
    request_ = wanted->request;
    EditedFilesMade out{.made = EditsMade{request_}};
    const bool moved = std::exchange(root_, wanted->root) != wanted->root;
    std::erase_if(applied_, [&](const auto& entry) {
        const GameFile& file = entry.first;
        if (!moved && wanted->edits.contains(file)) {
            return false;
        }
        game.restoreFile(file.archive, nameOf(file));
        out.files.push_back({file, std::nullopt});
        return true;
    });
    for (const auto& [file, edit] : wanted->edits) {
        Applied next{edit, fileTimes(root_, edit)};
        if (const auto found = applied_.find(file);
            found != applied_.end() && found->second == next && !wanted->dropped.contains(file)) {
            continue;
        }
        applied_[file] = std::move(next);
        try {
            stagekit::Bytes data = buildFile(game, file, edit, root_);
            game.replaceFile(file.archive, nameOf(file), data);
            out.files.push_back({file, std::move(data)});
        } catch (const std::exception& error) {
            game.restoreFile(file.archive, nameOf(file));
            report(std::format("{}: {}", stemOf(file), error.what()));
            out.files.push_back({file, std::nullopt});
        }
    }
    return out;
}

}  // namespace stageforge
