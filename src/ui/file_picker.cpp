#include "ui/file_picker.hpp"

#include <format>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

void drop(SDL_EventType type, const char* data, void* source) {
    SDL_Event event{};
    event.type = type;
    event.drop.data = SDL_strdup(data);
    event.drop.source = static_cast<const char*>(source);
    SDL_PushEvent(&event);
}

void dropFiles(void* source, const char* const* files, int) {
    if (files == nullptr) {
        drop(SDL_EVENT_DROP_TEXT, SDL_GetError(), source);
        return;
    }
    for (; *files != nullptr; ++files) {
        drop(SDL_EVENT_DROP_FILE, *files, source);
    }
}

}  // namespace

void FilePicker::pick(const FileChoice& choice, Use use, Failed failed) {
    asked_[choice.name] = {std::move(use), std::move(failed)};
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
    const auto found = asked_.find(event.source);
    if (found == asked_.end()) {
        return false;
    }
    if (event.type == SDL_EVENT_DROP_TEXT) {
        const std::string problem =
            std::format("The window to choose a file did not open: {}", event.data);
        if (found->second.failed) {
            found->second.failed(problem);
        }
        stagekit::fail("{}", problem);
    }
    found->second.use(event.data);
    return true;
}

}  // namespace stageforge
