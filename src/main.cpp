#include <SDL3/SDL_main.h>
#include <SDL3/SDL_messagebox.h>

#include <iostream>

#include "app/headless_run.hpp"
#include "app/window.hpp"
#include "stagekit/utility/process.hpp"

int main(int count, char** arguments) {
    bool isVisible = false;
    try {
        stagekit::stopChildrenOnExit();
        const auto options =
            stageforge::Options::parse({arguments, static_cast<std::size_t>(count)});
        isVisible = !options.hidden();
        stageforge::Window window(options);
        if (options.hidden()) {
            return stageforge::HeadlessRun(window, options).run();
        }
        window.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "stageforge: " << error.what() << '\n';
        if (isVisible) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Stageforge had to close", error.what(),
                                     nullptr);
        }
        return 1;
    }
}
