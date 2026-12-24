#include "platform/sound_player.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

class Lock {
public:
    explicit Lock(SDL_AudioStream* stream) : stream_(stream) { SDL_LockAudioStream(stream_); }
    ~Lock() { SDL_UnlockAudioStream(stream_); }
    Lock(const Lock&) = delete;
    Lock& operator=(const Lock&) = delete;

private:
    SDL_AudioStream* stream_;
};

}  // namespace

void SoundPlayer::play(Sound sound, double from) {
    stop();
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        stagekit::fail("sound: {}", SDL_GetError());
    }
    sound_ = std::move(sound);
    next_ = std::min(static_cast<std::size_t>(std::max(0.0, from) * sound_->rate),
                     sound_->frames() - 1);
    const SDL_AudioSpec format{SDL_AUDIO_S16, static_cast<int>(sound_->channels),
                               static_cast<int>(sound_->rate)};
    stream_.reset(
        SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, feed, this));
    if (!stream_ || !SDL_ResumeAudioStreamDevice(stream_.get())) {
        stop();
        stagekit::fail("sound: {}", SDL_GetError());
    }
}

void SoundPlayer::stop() {
    stream_.reset();
    sound_.reset();
}

std::optional<double> SoundPlayer::position() const {
    if (!stream_) {
        return std::nullopt;
    }
    const Lock lock(stream_.get());
    if (next_ == sound_->frames() && SDL_GetAudioStreamAvailable(stream_.get()) == 0) {
        return std::nullopt;
    }
    return static_cast<double>(next_) / sound_->rate;
}

void SDLCALL SoundPlayer::feed(void* user, SDL_AudioStream* stream, int wanted, int) {
    auto& player = *static_cast<SoundPlayer*>(user);
    const stagekit::Sound& sound = *player.sound_;
    const std::size_t end = sound.loop ? sound.loop->end : sound.frames();
    const std::size_t frameSize = sound.channels * sizeof(std::int16_t);
    std::size_t left = static_cast<std::size_t>(std::max(wanted, 0)) / frameSize;
    while (left > 0 && player.next_ < end) {
        const std::size_t count = std::min(left, end - player.next_);
        SDL_PutAudioStreamData(stream, &sound.samples[player.next_ * sound.channels],
                               static_cast<int>(count * frameSize));
        player.next_ += count;
        left -= count;
        if (player.next_ == end && sound.loop) {
            player.next_ = sound.loop->start;
        }
    }
}

}  // namespace stageforge
