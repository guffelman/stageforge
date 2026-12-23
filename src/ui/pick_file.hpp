#pragma once

#include <SDL3/SDL.h>

#include <optional>

namespace stageforge {

enum class FileKind { Model, Motion, Game };

void pickFile(SDL_Window* window, FileKind kind);
[[nodiscard]] std::optional<FileKind> pickedKind(const SDL_DropEvent& event);

}  // namespace stageforge
