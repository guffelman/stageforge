#include "assets/own_blend.hpp"

#include <format>
#include <utility>

#include "scene/level.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/level/piece_file.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

void addPlaced(const level::CustomModel& model, const stagekit::Matrix& place,
               std::vector<stagekit::PlacedModel>& out) {
    for (const stagekit::SceneObject& object : model.scene.objects) {
        if (object.drawn) {
            out.push_back({object.model, place * object.matrix});
        }
    }
}

std::string freeName(const fs::path& folder, const std::string& stem) {
    std::string name = std::format("models/{}.blend", stem);
    for (int number = 2; fs::exists(folder / name); ++number) {
        name = std::format("models/{} {}.blend", stem, number);
    }
    return name;
}

}  // namespace

std::string ownBlend(const fs::path& folder, const std::string& model, level::ModelCache& cache) {
    const fs::path file = folder / model;
    const std::string extension = stagekit::lowerExtension(file);
    if (extension == ".blend") {
        return model;
    }
    const std::string name = freeName(folder, file.stem().string());
    fs::create_directories(folder / "models");
    if (extension == level::kPieceExtension) {
        std::vector<stagekit::PlacedModel> parts;
        addPlaced(*cache.load(file, model), {}, parts);
        stagekit::convertToBlend(parts, folder / name);
    } else {
        stagekit::convertToBlend(file, folder / name);
    }
    return name;
}

std::vector<stagekit::PlacedModel> modelsAround(const fs::path& folder, const Surroundings& around,
                                                level::ModelCache& cache) {
    const stagekit::Matrix seen = around.center.placement().matrix().inverse();
    std::vector<stagekit::PlacedModel> out;
    for (const Object& object : around.neighbours) {
        addPlaced(*cache.load(folder, object), seen * object.placement().matrix(), out);
    }
    return out;
}

}  // namespace stageforge
