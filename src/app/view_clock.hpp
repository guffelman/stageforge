#pragma once

#include <SDL3/SDL_stdinc.h>

#include <optional>

namespace stageforge {

class ViewClock {
public:
    void touch(Uint64 now) { touched_ = now; }
    void change() { changed_ = true; }
    void arrive() { arrived_ = true; }
    void setBusy(bool busy);
    void setAnimated(bool animated) { animated_ = animated; }
    void setStills(unsigned stills) { stills_ = stills; }

    [[nodiscard]] bool due(Uint64 now) const { return dueAt(now) <= now; }
    [[nodiscard]] int rest(Uint64 now, int most) const;
    [[nodiscard]] Uint64 drawn(Uint64 now);
    [[nodiscard]] unsigned still() const { return still_; }
    [[nodiscard]] bool isDone() const {
        return !changed_ && !arrived_ && !busy_ && still_ >= stills_;
    }

private:
    [[nodiscard]] Uint64 dueAt(Uint64 now) const;
    [[nodiscard]] bool moves(Uint64 now) const;

    std::optional<Uint64> touched_;
    Uint64 drawn_ = 0;
    unsigned stills_ = 0;
    unsigned still_ = 0;
    bool changed_ = true;
    bool arrived_ = false;
    bool busy_ = false;
    bool animated_ = false;
};

}  // namespace stageforge
