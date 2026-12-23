#pragma once

#include <vector>

#include "render/instance.hpp"
#include "scene/camera.hpp"

namespace stageforge {

struct Pointer {
    Ray ray;
    ScreenPoint point;
    float aspect = 1;
    bool snap = false;
    bool add = false;
};

class IPointerTool {
public:
    IPointerTool() = default;
    IPointerTool(const IPointerTool&) = delete;
    IPointerTool& operator=(const IPointerTool&) = delete;
    virtual ~IPointerTool() = default;

    virtual void hover(const Pointer&) {}
    virtual void press(const Pointer& pointer) = 0;
    virtual void drag(const Pointer&) {}
    virtual void release() {}
    virtual void reset() = 0;
    virtual bool update(float) { return false; }
    [[nodiscard]] virtual bool dragging() const { return false; }
    [[nodiscard]] virtual std::vector<Instance> instances() const { return {}; }
};

}  // namespace stageforge
