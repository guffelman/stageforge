#pragma once

#include <filesystem>
#include <functional>
#include <vector>

#include "assets/actor_models.hpp"
#include "courage/level/swaps.hpp"
#include "scene/level.hpp"

namespace stageforge {

inline constexpr std::string_view kGameSource = "game:";

struct ClipInfo {
    GameFile name;
    stagekit::Playback playback;
    std::size_t entry = 0;
};

[[nodiscard]] GameFile bodyFile(const ActorModel& model, const std::string& stage);
[[nodiscard]] std::vector<ClipInfo> findClips(stagekit::GameData& game, const ActorModel& model,
                                              const std::string& stage);
[[nodiscard]] stagekit::JointAnimation readClip(stagekit::GameData& game, const GameFile& clip);
[[nodiscard]] stagekit::JointAnimation readSwap(stagekit::GameData& game, const GameFile& clip,
                                                const Swap& swap, const std::string& stage,
                                                const std::filesystem::path& folder);
void writeBlend(stagekit::GameData& game, const ActorModel& model, const std::string& stage,
                const GameFile& clip, const stagekit::JointAnimation& animation,
                const std::filesystem::path& target);
[[nodiscard]] std::vector<std::string> motionNames(const std::filesystem::path& file);
[[nodiscard]] std::string importFile(
    const std::filesystem::path& file, const std::filesystem::path& folder,
    const std::function<void(const std::filesystem::path&)>& check);

}  // namespace stageforge
