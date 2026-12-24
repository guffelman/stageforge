#include "ui/file_picker.hpp"

#include <utility>

namespace stageforge {
namespace {

void dropFiles(void* source, const char* const* files, int) {
    if (files == nullptr) {
        SDL_Log("the file dialog did not open: %s", SDL_GetError());
        return;
    }
    for (; *files != nullptr; ++files) {
        SDL_Event event{};
        event.type = SDL_EVENT_DROP_FILE;
        event.drop.data = SDL_strdup(*files);
        event.drop.source = static_cast<const char*>(source);
        SDL_PushEvent(&event);
    }
}

}  // namespace

void FilePicker::pick(const FileChoice& choice, Use use) {
    uses_[choice.name] = std::move(use);
    types_ = choice.types;
    filter_ = {choice.title, types_.c_str()};
    auto* source = const_cast<char*>(choice.name);
    switch (choice.dialog) {
        case FileChoice::Dialog::OpenOne:
        case FileChoice::Dialog::OpenMany:
            return SDL_ShowOpenFileDialog(dropFiles, source, window_, &filter_, 1, nullptr,
                                          choice.dialog == FileChoice::Dialog::OpenMany);
        case FileChoice::Dialog::OpenFolder:
            return SDL_ShowOpenFolderDialog(dropFiles, source, window_, nullptr, false);
        case FileChoice::Dialog::Save:
            return SDL_ShowSaveFileDialog(dropFiles, source, window_, &filter_, 1, nullptr);
    }
}

bool FilePicker::take(const SDL_DropEvent& event) const {
    if (event.source == nullptr) {
        return false;
    }
    const auto found = uses_.find(event.source);
    if (found == uses_.end()) {
        return false;
    }
    found->second(event.data);
    return true;
}

}  // namespace stageforge
