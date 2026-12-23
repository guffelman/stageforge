#pragma once

#include "app/options.hpp"

namespace stageforge {

class Window;

class HeadlessRun {
public:
    HeadlessRun(Window& window, const Options& options) : window_(window), options_(options) {}

    int run();

private:
    void applyOptions();
    int exportMod();
    int play();
    void shoot();

    Window& window_;
    const Options& options_;
};

}  // namespace stageforge
