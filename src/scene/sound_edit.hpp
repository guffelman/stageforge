#pragma once

#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <utility>

#include "stagekit/formats/sound.hpp"

namespace stageforge {

struct SoundEdit {
    std::string source;
    double from = 0;
    double to = 0;
    double volume = 1;
    double fadeIn = 0;
    double fadeOut = 0;
    bool loops = false;
    double loopFrom = 0;
    bool operator==(const SoundEdit&) const = default;
};

using SoundEdits = std::map<std::string, SoundEdit>;

inline constexpr double kLoudest = 2;
inline constexpr std::array<std::pair<const char*, double SoundEdit::*>, 6> kSoundNumbers{{
    {"from", &SoundEdit::from},
    {"to", &SoundEdit::to},
    {"volume", &SoundEdit::volume},
    {"fadeIn", &SoundEdit::fadeIn},
    {"fadeOut", &SoundEdit::fadeOut},
    {"loopFrom", &SoundEdit::loopFrom},
}};

[[nodiscard]] SoundEdit editOf(const stagekit::Sound& sound);
[[nodiscard]] stagekit::Sound applyEdit(const stagekit::Sound& sound, const SoundEdit& edit);

inline constexpr std::string_view kSoundEdits = "sounds.json";

[[nodiscard]] SoundEdits readSoundEdits(const std::filesystem::path& file);
void writeSoundEdits(const std::filesystem::path& file, const SoundEdits& edits);

}  // namespace stageforge
