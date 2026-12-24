#pragma once

#include <SDL3/SDL.h>

#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace stageforge {

struct FileChoice {
    enum class Dialog { OpenOne, OpenMany, OpenFolder, Save };

    const char* name;
    Dialog dialog = Dialog::OpenOne;
    const char* title = "";
    std::string types{};
};

class FilePicker {
public:
    using Use = std::function<void(const std::filesystem::path&)>;

    explicit FilePicker(SDL_Window* window) : window_(window) {}

    void pick(const FileChoice& choice, Use use);
    [[nodiscard]] bool take(const SDL_DropEvent& event) const;

private:
    SDL_Window* window_;
    std::string types_;
    SDL_DialogFileFilter filter_{};
    std::map<std::string, Use, std::less<>> uses_;
};

}  // namespace stageforge
