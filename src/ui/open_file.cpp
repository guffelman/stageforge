#include "ui/open_file.hpp"

#include <SDL3/SDL.h>

#include <format>
#include <string>
#include <vector>

#include "courage/stage/surface_kinds.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

std::string fileUrl(const std::filesystem::path& file) {
    const std::string path = std::filesystem::absolute(file).generic_string();
    std::string out = path.starts_with('/') ? "file://" : "file:///";
    for (const char letter : path) {
        const auto code = static_cast<unsigned char>(letter);
        const bool plain = (code >= 'a' && code <= 'z') || (code >= 'A' && code <= 'Z') ||
                           (code >= '0' && code <= '9') ||
                           std::string_view("/:._-~").find(letter) != std::string_view::npos;
        if (plain) {
            out += letter;
        } else {
            out += std::format("%{:02X}", code);
        }
    }
    return out;
}

bool start(const std::vector<std::string>& command) {
    std::vector<const char*> arguments;
    for (const std::string& argument : command) {
        arguments.push_back(argument.c_str());
    }
    arguments.push_back(nullptr);
    const SDL_PropertiesID options = SDL_CreateProperties();
    SDL_SetPointerProperty(options, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, arguments.data());
    SDL_SetBooleanProperty(options, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    SDL_Process* process = SDL_CreateProcessWithProperties(options);
    SDL_DestroyProperties(options);
    SDL_DestroyProcess(process);
    return process != nullptr;
}

}  // namespace

void openBlender(const std::filesystem::path& file) {
    if (!start(stagekit::liveBlender(file, stagekit::surfaceTitles()))) {
        stagekit::fail("Blender did not start, open {} yourself", file.string());
    }
}

void openFolder(const std::filesystem::path& folder) {
    if (!std::filesystem::is_directory(folder)) {
        stagekit::fail("save first, then the mod is in {}", folder.string());
    }
#ifdef __APPLE__
    const bool opened = folder.has_extension() ? start({"/usr/bin/open", "-R", folder.string()})
                                               : SDL_OpenURL(fileUrl(folder).c_str());
#else
    const bool opened = SDL_OpenURL(fileUrl(folder).c_str());
#endif
    if (!opened) {
        stagekit::fail("could not open {}", folder.string());
    }
}

void openPicture(const std::filesystem::path& file) {
    if (!SDL_OpenURL(fileUrl(file).c_str())) {
        stagekit::fail("could not open {}", file.string());
    }
}

void openFile(const std::filesystem::path& file) {
#ifdef __APPLE__
    const bool opened = start({"/usr/bin/open", "-t", std::filesystem::absolute(file).string()});
#else
    const bool opened = SDL_OpenURL(fileUrl(file).c_str());
#endif
    if (!opened) {
        stagekit::fail("could not open {}", file.string());
    }
}

}  // namespace stageforge
