#include "app/view_input.hpp"

#include "platform/menu.hpp"

namespace stageforge {
namespace {

bool isHeld(SDL_Keymod keys) { return (SDL_GetModState() & keys) != 0; }

}  // namespace

void ViewInput::handle(const SDL_Event& event, const Area& view) {
    switch (event.type) {
        case SDL_EVENT_MOUSE_MOTION: return move(event.motion, view);
        case SDL_EVENT_MOUSE_WHEEL: return scroll(event.wheel, view);
        case SDL_EVENT_MOUSE_BUTTON_DOWN: return press(event.button, view);
        default: return;
    }
}

void ViewInput::move(const SDL_MouseMotionEvent& motion, const Area& view) {
    if (looking_) {
        editor_.navigator().camera().look(motion.xrel, motion.yrel);
        return;
    }
    IPointerTool& tool = editor_.pointerTool();
    const Pointer pointer = pointerAt(motion.x, motion.y, view);
    if (tool.dragging()) {
        tool.drag(pointer);
    } else {
        tool.hover(pointer);
    }
}

void ViewInput::scroll(const SDL_MouseWheelEvent& wheel, const Area& view) {
    Camera& camera = editor_.navigator().camera();
    if (looking_) {
        camera.changeSpeed(wheel.y);
    } else if (view.holds(wheel.mouse_x, wheel.mouse_y)) {
        camera.dolly(wheel.y);
    }
}

void ViewInput::press(const SDL_MouseButtonEvent& button, const Area& view) {
    if (!view.holds(button.x, button.y)) {
        return;
    }
    if (button.button == SDL_BUTTON_LEFT) {
        editor_.pointerTool().press(pointerAt(button.x, button.y, view));
    } else {
        look(true);
    }
}

bool ViewInput::release(const SDL_MouseButtonEvent& button) {
    if (button.button == SDL_BUTTON_LEFT) {
        editor_.pointerTool().release();
        return false;
    }
    const bool ended = looking_;
    look(false);
    return ended;
}

void ViewInput::look(bool on) {
    if (looking_ != on) {
        looking_ = on;
        SDL_SetWindowRelativeMouseMode(window_, on);
    }
}

Pointer ViewInput::pointerAt(float x, float y, const Area& view) const {
    const ScreenPoint point{(x - view.x) / view.width * 2 - 1, 1 - (y - view.y) / view.height * 2};
    return {.ray = editor_.navigator().camera().ray(point.x, point.y, view.aspect()),
            .point = point,
            .aspect = view.aspect(),
            .snap = isHeld(kCommandKeys),
            .add = isHeld(SDL_KMOD_SHIFT)};
}

FlyInput ViewInput::fly() const {
    if (isHeld(kCommandKeys)) {
        return {};
    }
    const bool* keys = SDL_GetKeyboardState(nullptr);
    const auto axis = [&](SDL_Scancode more, SDL_Scancode less) {
        return static_cast<float>(keys[more]) - static_cast<float>(keys[less]);
    };
    return {axis(SDL_SCANCODE_W, SDL_SCANCODE_S), axis(SDL_SCANCODE_D, SDL_SCANCODE_A),
            axis(SDL_SCANCODE_E, SDL_SCANCODE_Q), isHeld(SDL_KMOD_SHIFT)};
}

}  // namespace stageforge
