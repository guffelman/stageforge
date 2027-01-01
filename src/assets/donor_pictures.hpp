#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "assets/pack_pictures.hpp"
#include "assets/room_mesh.hpp"
#include "courage/game/game_data.hpp"

namespace stageforge {

class DonorPictures {
public:
    explicit DonorPictures(PackPictures& packs) : packs_(packs) {}

    void useGame(stagekit::GameData& game);
    void forget();
    [[nodiscard]] std::string fill(MeshData& mesh, std::size_t first, const stagekit::Model& model);

private:
    struct Donor {
        stagekit::Image image;
        stagekit::TextureKey key;
        std::string problem;
    };
    using Textures = std::vector<stagekit::Texture>;

    [[nodiscard]] const Donor& find(const std::string& entry);
    [[nodiscard]] Donor read(const std::string& entry);
    [[nodiscard]] const Textures& texturesOf(const std::string& archive, const std::string& model);

    PackPictures& packs_;
    stagekit::GameData* game_ = nullptr;
    std::map<std::string, Donor> donors_;
    std::map<std::pair<std::string, std::string>, Textures> textures_;
};

[[nodiscard]] bool hasDonors(const stagekit::Model& model);
[[nodiscard]] std::string takeDonors(stagekit::Model& model, const stagekit::Archive& archive,
                                     const std::string& file);

}  // namespace stageforge
