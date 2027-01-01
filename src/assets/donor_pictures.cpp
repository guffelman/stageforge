#include "assets/donor_pictures.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <utility>

#include "stagekit/import/gltf_meshes.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/text.hpp"

namespace stageforge {
namespace {

using stagekit::Texture;
using stagekit::importer::Json;

constexpr const char* kNoGame =
    "This model has textures of the game. Choose your game disc to see them";

const std::string& fileIn(const stagekit::Archive& archive, const std::string& name) {
    const std::string wanted = stagekit::lower(name);
    const std::string* found = nullptr;
    for (const auto& [file, data] : archive.files()) {
        if (stagekit::lower(file) != wanted) {
            continue;
        }
        if (found != nullptr) {
            stagekit::fail("the archive has more than one {}", name);
        }
        found = &file;
    }
    if (found == nullptr) {
        stagekit::fail("the archive has no {}", name);
    }
    return *found;
}

std::size_t placeOf(const Json& index, const std::vector<Texture>& textures) {
    const auto place = index.get<double>();
    if (!(place >= 0 && place < static_cast<double>(textures.size())) ||
        place != std::floor(place)) {
        stagekit::fail("the model has no texture {}", index.dump());
    }
    return static_cast<std::size_t>(place);
}

const Texture& pick(const std::vector<Texture>& textures, const std::string& name,
                    const Json& donor) {
    constexpr std::size_t kIndex = 3;
    auto found = std::ranges::find(textures, name, &Texture::name);
    if (donor.size() > kIndex) {
        const std::size_t place = placeOf(donor[kIndex], textures);
        found = textures[place].name == name ? textures.begin() + static_cast<std::ptrdiff_t>(place)
                                             : textures.end();
    }
    if (found == textures.end() || found->external()) {
        stagekit::fail("the model has no such texture");
    }
    return *found;
}

}  // namespace

bool hasDonors(const stagekit::Model& model) {
    return std::ranges::any_of(model.textures,
                               [](const Texture& texture) { return !texture.donor.empty(); });
}

std::string takeDonors(stagekit::Model& model, const stagekit::Archive& archive,
                       const std::string& file) {
    const std::string name = stagekit::importer::textureListFile(file).string();
    const stagekit::Bytes* list = archive.find(name);
    if (list == nullptr) {
        return {};
    }
    std::string problem;
    const auto attempt = [&](const auto& read) {
        try {
            read();
        } catch (const std::exception& error) {
            problem = std::format("{}: {}", name, error.what());
        }
    };
    attempt([&] {
        const std::string text(list->begin(), list->end());
        const Json listed = stagekit::parseJson(text);
        for (const Json& entry : listed.at("textures")) {
            attempt([&] {
                const Json donor = entry.value("donor", Json());
                if (donor.is_null()) {
                    return;
                }
                Texture& texture = model.textures[placeOf(entry.at("index"), model.textures)];
                if (entry.value("name", texture.name) != texture.name) {
                    stagekit::fail("texture {} is {}, not {}", entry.at("index").dump(),
                                   texture.name, entry.at("name").dump());
                }
                texture.donor = donor.dump();
            });
        }
    });
    return problem;
}

void DonorPictures::useGame(stagekit::GameData& game) {
    game_ = &game;
    forget();
}

void DonorPictures::forget() {
    donors_.clear();
    textures_.clear();
}

std::string DonorPictures::fill(MeshData& mesh, std::size_t first, const stagekit::Model& model) {
    std::string problem;
    for (std::size_t index = 0; index < model.textures.size(); ++index) {
        const Texture& texture = model.textures[index];
        if (texture.donor.empty()) {
            continue;
        }
        if (game_ == nullptr) {
            return kNoGame;
        }
        const Donor& donor = find(texture.donor);
        if (!donor.problem.empty()) {
            problem = problem.empty()
                          ? std::format("The game's texture for {} cannot be shown. {}: {}",
                                        texture.name, texture.donor, donor.problem)
                          : problem;
            continue;
        }
        mesh.images[first + index] = donor.image;
        mesh.imageKeys[first + index] = donor.key;
        packs_.apply(mesh.images[first + index], donor.key);
    }
    return problem;
}

const DonorPictures::Donor& DonorPictures::find(const std::string& entry) {
    const auto found = donors_.find(entry);
    return found != donors_.end() ? found->second
                                  : donors_.emplace(entry, read(entry)).first->second;
}

DonorPictures::Donor DonorPictures::read(const std::string& entry) {
    try {
        const Json donor = stagekit::parseJson(entry);
        std::string archive = donor.at(0).get<std::string>();
        archive.insert(0, archive.starts_with('/') ? "" : "/");
        const Texture& texture = pick(texturesOf(archive, donor.at(1).get<std::string>()),
                                      donor.at(2).get<std::string>(), donor);
        return {stagekit::Image::decode(texture), stagekit::keyOf(texture), {}};
    } catch (const std::exception& error) {
        return {{}, {}, error.what()};
    }
}

const DonorPictures::Textures& DonorPictures::texturesOf(const std::string& archive,
                                                         const std::string& model) {
    const std::pair key(archive, model);
    auto found = textures_.find(key);
    if (found == textures_.end()) {
        if (!game_->disc().has(archive)) {
            stagekit::fail("the game has no such file");
        }
        const std::string& file = fileIn(game_->archive(archive), model);
        Textures textures = stagekit::Model::read(game_->originalFile(archive, file)).textures;
        found = textures_.emplace(key, std::move(textures)).first;
    }
    return found->second;
}

}  // namespace stageforge
