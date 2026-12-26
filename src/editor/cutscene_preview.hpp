#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "editor/cast_preview.hpp"
#include "editor/navigator.hpp"
#include "stagekit/stage/cutscene.hpp"

namespace stageforge {

class CutscenePreview {
public:
    struct Shown {
        unsigned number = 0;
        std::size_t shot = 0;
        std::string text;
        float dark = 0;
    };

    CutscenePreview(Navigator& navigator, CastPreview& cast) : navigator_(navigator), cast_(cast) {}

    void play(stagekit::Cutscene scene);
    void stop();
    bool update(float seconds);

    [[nodiscard]] std::optional<Shown> shown() const;

private:
    struct Playing {
        stagekit::Cutscene scene;
        StageView before;
        float lens = kUsualLens;
        std::size_t shot = 0;
        float passed = 0;
    };

    Navigator& navigator_;
    CastPreview& cast_;
    std::optional<Playing> playing_;
};

}  // namespace stageforge
