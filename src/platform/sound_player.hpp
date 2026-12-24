#pragma once

#include <SDL3/SDL.h>

#include <memory>
#include <optional>

#include "stagekit/formats/sound.hpp"

namespace stageforge {

class SoundPlayer {
public:
    using Sound = std::shared_ptr<const stagekit::Sound>;

    void play(Sound sound, double from);
    void stop();
    [[nodiscard]] std::optional<double> position() const;
    [[nodiscard]] const stagekit::Sound* sound() const { return sound_.get(); }

private:
    struct Close {
        void operator()(SDL_AudioStream* stream) const { SDL_DestroyAudioStream(stream); }
    };

    static void SDLCALL feed(void* user, SDL_AudioStream* stream, int wanted, int total);

    Sound sound_;
    std::size_t next_ = 0;
    std::unique_ptr<SDL_AudioStream, Close> stream_;
};

}  // namespace stageforge
