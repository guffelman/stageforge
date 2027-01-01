#include "assets/pack_pictures.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

using stagekit::Image;
namespace fs = std::filesystem;

constexpr int kLargest = 1024;

Image fitted(Image image) {
    const int longest = std::max(image.width, image.height);
    if (longest <= kLargest) {
        return image;
    }
    const auto scaled = [&](int size) { return std::max(1, size * kLargest / longest); };
    return image.scaled(scaled(image.width), scaled(image.height));
}

bool isCompressed(const fs::path& file) { return stagekit::lowerExtension(file) == ".dds"; }

}  // namespace

void PackPictures::set(std::vector<fs::path> folders) {
    const std::scoped_lock lock(mutex_);
    wanted_ = std::move(folders);
}

bool PackPictures::update() {
    std::optional<std::vector<fs::path>> folders;
    {
        const std::scoped_lock lock(mutex_);
        folders = std::exchange(wanted_, std::nullopt);
    }
    if (!folders) {
        return false;
    }
    packs_.clear();
    std::ranges::transform(*folders, std::back_inserter(packs_), stagekit::TexturePack::read);
    return true;
}

void PackPictures::apply(ActorData& actor) {
    for (ActorBody& body : actor.bodies) {
        apply(body.mesh);
    }
}

void PackPictures::apply(SkyData& sky) {
    for (MeshData* mesh : {&sky.dome, &sky.haze, &sky.clouds}) {
        apply(*mesh);
    }
    if (sky.sun) {
        apply(*sky.sun);
    }
}

void PackPictures::apply(MeshData& mesh) {
    if (packs_.empty()) {
        return;
    }
    for (std::size_t index = 0; index < mesh.imageKeys.size(); ++index) {
        apply(mesh.images[index], mesh.imageKeys[index]);
    }
}

void PackPictures::apply(Image& image, const stagekit::TextureKey& key) {
    const auto file = find(key);
    if (!file || isCompressed(*file)) {
        return;
    }
    try {
        image = fitted(Image::read(*file));
    } catch (const stagekit::Error& error) {
        problems_.emplace_back(error.what());
    }
}

std::optional<fs::path> PackPictures::find(const stagekit::TextureKey& key) const {
    for (const stagekit::TexturePack& pack : packs_) {
        if (auto file = pack.find(key)) {
            return file;
        }
    }
    return std::nullopt;
}

}  // namespace stageforge
