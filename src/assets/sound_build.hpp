#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "project/sound_edit.hpp"
#include "stagekit/game/disc.hpp"

namespace stageforge {

struct SoundMade {
    std::filesystem::path project;
    std::string name;
    std::optional<SoundEdit> edit;
    SoundEdit usual;
    double seconds = 0;
    double evenVolume = 1;
    std::vector<std::uint8_t> peaks;
    std::shared_ptr<const stagekit::Sound> result;
    stagekit::Bytes file;
    std::string problem;
};

struct SoundCopied {
    std::filesystem::path project;
    std::string name;
    SoundEdit edit;
};

[[nodiscard]] std::vector<std::string> musicOf(const stagekit::Disc& disc);
[[nodiscard]] std::string musicPath(const std::string& name);
[[nodiscard]] SoundMade makeMusic(stagekit::Disc& disc, const std::string& name,
                                  const std::optional<SoundEdit>& edit,
                                  const std::filesystem::path& root);
[[nodiscard]] SoundMade makeSound(const std::string& name, const std::optional<SoundEdit>& edit,
                                  const std::filesystem::path& root);
void writeMusic(stagekit::Disc& disc, const std::string& name, const std::filesystem::path& target);

}  // namespace stageforge
