#include "ui/pick_file.hpp"

#include <algorithm>
#include <array>

namespace stageforge {
namespace {

struct Choice {
    const char* source;
    SDL_DialogFileFilter filter;
    bool many;
};

constexpr std::array<Choice, 3> kChoices{{
    {"model", {"Models", "glb;gltf;blend"}, true},
    {"motion", {"Animations", "fbx;bvh;glb;gltf;blend;bck"}, false},
    {"game", {"All files", "*"}, false},
}};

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

void pickFile(SDL_Window* window, FileKind kind) {
    const Choice& choice = kChoices[static_cast<std::size_t>(kind)];
    SDL_ShowOpenFileDialog(dropFiles, const_cast<char*>(choice.source), window, &choice.filter, 1,
                           nullptr, choice.many);
}

std::optional<FileKind> pickedKind(const SDL_DropEvent& event) {
    const auto found = std::ranges::find(kChoices, event.source, &Choice::source);
    if (found == kChoices.end()) {
        return std::nullopt;
    }
    return static_cast<FileKind>(found - kChoices.begin());
}

}  // namespace stageforge
