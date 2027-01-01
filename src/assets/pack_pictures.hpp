#pragma once

#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/room_mesh.hpp"
#include "assets/sky_models.hpp"
#include "stagekit/formats/texture_pack.hpp"

namespace stageforge {

class PackPictures {
public:
    void set(std::vector<std::filesystem::path> folders);
    [[nodiscard]] bool update();
    void apply(RoomData& room) { apply(room.mesh); }
    void apply(ActorData& actor);
    void apply(SkyData& sky);
    void apply(stagekit::Image& image, const stagekit::TextureKey& key);
    [[nodiscard]] std::vector<std::string> takeProblems() { return std::exchange(problems_, {}); }

private:
    void apply(MeshData& mesh);
    [[nodiscard]] std::optional<std::filesystem::path> find(const stagekit::TextureKey& key) const;

    std::mutex mutex_;
    std::optional<std::vector<std::filesystem::path>> wanted_;
    std::vector<stagekit::TexturePack> packs_;
    std::vector<std::string> problems_;
};

}  // namespace stageforge
