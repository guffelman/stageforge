#pragma once

#include <SDL3/SDL.h>

#include "editor/editor.hpp"
#include "render/frame.hpp"

namespace stageforge {

class ViewInput {
public:
    ViewInput(SDL_Window* window, Editor& editor) : window_(window), editor_(editor) {}

    void handle(const SDL_Event& event, const Area& view);
    bool release(const SDL_MouseButtonEvent& button);

    [[nodiscard]] bool busy() const { return looking_ || editor_.pointerTool().dragging(); }
    [[nodiscard]] FlyInput fly() const;

private:
    void move(const SDL_MouseMotionEvent& motion, const Area& view);
    void scroll(const SDL_MouseWheelEvent& wheel, const Area& view);
    void press(const SDL_MouseButtonEvent& button, const Area& view);
    void look(bool on);
    [[nodiscard]] Pointer pointerAt(float x, float y, const Area& view) const;

    SDL_Window* window_;
    Editor& editor_;
    bool looking_ = false;
};

}  // namespace stageforge
