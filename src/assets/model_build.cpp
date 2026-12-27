#include "assets/model_build.hpp"

#include <algorithm>
#include <format>

#include "stagekit/export/character.hpp"
#include "stagekit/formats/image.hpp"
#include "stagekit/formats/material_effect.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/import/character.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;
using stagekit::GameData;
using stagekit::Image;
using stagekit::Model;
using stagekit::Texture;

std::string pictureKey(const Image& image) {
    Hash hash;
    hash.add(static_cast<std::uint64_t>(image.width)).add(static_cast<std::uint64_t>(image.height));
    for (const stagekit::Color& pixel : image.pixels) {
        for (const std::uint8_t channel : pixel) {
            hash.add(std::uint64_t{channel});
        }
    }
    return std::format("{:016x}.png", hash.value());
}

PictureInfo describe(const Texture& texture, const fs::path& previews) {
    PictureInfo out{texture.name, texture.width(), texture.height(), {}};
    if (texture.external()) {
        return out;
    }
    const Image image = Image::decode(texture);
    out.preview = pictureKey(image);
    if (const fs::path file = previews / out.preview; !fs::exists(file)) {
        fs::create_directories(previews);
        image.savePng(file);
    }
    return out;
}

void repaint(std::vector<Texture>& textures, const ModelEdit& edit, const fs::path& root) {
    for (const auto& [name, file] : edit.pictures) {
        const Image image = Image::read(root / file);
        for (Texture& texture : textures) {
            if (texture.name == name) {
                texture = repainted(texture, image);
            }
        }
    }
}

void change(stagekit::Material& material, const MaterialEdit& edit) {
    stagekit::MaterialLook look = lookOf(material);
    look.alpha = edit.alpha ? edit.alpha : look.alpha;
    look.doubleSided = edit.doubleSided.value_or(look.doubleSided);
    for (const auto& [name, color] : edit.colors) {
        look.colors[name] = color;
    }
    setLook(material, look);
}

bool addMarks(Model& model, const ModelEdit& edit) {
    bool marked = false;
    for (std::size_t index = 0; index < model.materials.size(); ++index) {
        const std::string& name = model.materials[index].name;
        const auto found = edit.materials.find(name);
        if (found == edit.materials.end() || !found->second.hasEffect) {
            continue;
        }
        if (!takesEffect(model.materials[index])) {
            stagekit::fail("{} already uses both of its colors, so it cannot have an effect", name);
        }
        addEffectMark(model, index);
        marked = true;
    }
    return marked;
}

void leaveOutside(Model& model, const Model& original, const Model& complete) {
    for (std::size_t index = 0; index < original.textures.size(); ++index) {
        if (model.textures.at(index) == complete.textures[index]) {
            model.textures[index] = original.textures[index];
        }
    }
}

stagekit::Bytes buildModel(GameData& game, const GameFile& file, const ModelEdit& edit,
                           const fs::path& root) {
    const stagekit::Bytes& data = game.originalFile(file.archive, nameOf(file));
    if (edit.source.ends_with(".bmd") && edit.pictures.empty() && edit.materials.empty()) {
        return stagekit::readFile(root / edit.source);
    }
    const Model original = Model::read(data);
    Model complete = original;
    game.findTextures(complete, file.archive);
    Model model = complete;
    const bool reshaped = !edit.source.empty();
    if (edit.source.ends_with(".bmd")) {
        model = Model::read(stagekit::readFile(root / edit.source));
    } else if (reshaped) {
        model = readCharacter(root / edit.source, complete);
    }
    repaint(model.textures, edit, root);
    for (stagekit::Material& material : model.materials) {
        if (const auto found = edit.materials.find(material.name); found != edit.materials.end()) {
            change(material, found->second);
        }
    }
    if (!edit.source.ends_with(".bmd")) {
        leaveOutside(model, original, complete);
    }
    const bool marked = addMarks(model, edit);
    return reshaped || marked ? model.writeSkinned() : model.writeOver(data);
}

Texture readPicture(const stagekit::Bytes& data, const GameFile& file) {
    return Texture::read(stemOf(file), data);
}

Model wholeModel(GameData& game, const GameFile& file) {
    return game.model(file.archive, nameOf(file));
}

}  // namespace

std::string nameOf(const GameFile& file) { return file.file.substr(file.file.rfind('/') + 1); }

std::string stemOf(const GameFile& file) { return fs::path(file.file).stem().string(); }

bool isPicture(const GameFile& file) { return file.file.ends_with(".bti"); }

GameFile withFolder(GameData& game, const GameFile& file) {
    for (const auto& [folder, files] : game.archive(file.archive).folders()) {
        if (files.contains(nameOf(file))) {
            return {file.archive, folder + "/" + nameOf(file)};
        }
    }
    stagekit::fail("{} has no {}", file.archive, file.file);
}

stagekit::Bytes buildFile(GameData& game, const GameFile& file, const ModelEdit& edit,
                          const fs::path& root) {
    if (!isPicture(file)) {
        return buildModel(game, file, edit, root);
    }
    std::vector<Texture> textures{readPicture(game.originalFile(file.archive, nameOf(file)), file)};
    repaint(textures, edit, root);
    return textures.front().write();
}

ModelDetails readDetails(GameData& game, const GameFile& file, const fs::path& previews) {
    ModelDetails out;
    out.file = file;
    if (isPicture(file)) {
        out.pictures.push_back(
            describe(readPicture(game.archive(file.archive).get(nameOf(file)), file), previews));
        return out;
    }
    const Model model = wholeModel(game, file);
    out.triangles = model.triangleCount();
    out.joints = model.skeleton.joints.size();
    for (const Texture& texture : model.textures) {
        PictureInfo picture = describe(texture, previews);
        if (std::ranges::find(out.pictures, picture) == out.pictures.end()) {
            out.pictures.push_back(std::move(picture));
        }
    }
    for (const stagekit::Material& material : model.materials) {
        MaterialInfo& info = out.materials.emplace_back(material.name, lookOf(material));
        for (const auto& slot : material.textures) {
            if (slot && *slot < model.textures.size()) {
                info.pictures.push_back(model.textures[*slot].name);
            }
        }
    }
    return out;
}

void writeModelBlend(GameData& game, const GameFile& file, const fs::path& target) {
    stagekit::makeBlend(target, {wholeModel(game, file), {}}, {});
}

void writePicture(GameData& game, const GameFile& file, const std::string& name,
                  const fs::path& target) {
    std::vector<Texture> textures;
    if (isPicture(file)) {
        textures.push_back(readPicture(game.archive(file.archive).get(nameOf(file)), file));
    } else {
        textures = wholeModel(game, file).textures;
    }
    const auto found = std::ranges::find(textures, name, &Texture::name);
    if (found == textures.end() || found->external()) {
        stagekit::fail("{} has no picture called {}", stemOf(file), name);
    }
    fs::create_directories(target.parent_path());
    Image::decode(*found).savePng(target);
}

}  // namespace stageforge
