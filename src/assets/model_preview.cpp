#include "assets/model_preview.hpp"

#include <algorithm>
#include <ranges>
#include <tuple>
#include <utility>

#include "courage/stage/flames.hpp"

namespace stageforge {
namespace {

ActorData previewOf(const stagekit::Scene& scene, std::string key) {
    ActorData out{.key = std::move(key)};
    MeshData& mesh = out.bodies.emplace_back().mesh;
    for (const stagekit::SceneObject& object : scene.objects) {
        if (object.drawn) {
            mesh.add(object.model, object.matrix, 0);
        }
        for (const stagekit::Mesh& part : object.model.meshes) {
            std::ranges::for_each(part.vertices, [&](const stagekit::Vertex& vertex) {
                out.bounds.add(object.matrix.point(vertex.position));
            });
        }
    }
    return out;
}

ModelPreview previewOf(const std::shared_ptr<const stagekit::level::CustomModel>& model,
                       DonorPictures& donors) {
    ModelPreview out{model, previewOf(model->scene, model->key), {}};
    MeshData& mesh = out.data.bodies.front().mesh;
    std::size_t first = 0;
    for (const stagekit::SceneObject& object : model->scene.objects) {
        if (object.drawn) {
            const std::string problem = donors.fill(mesh, first, object.model);
            out.problem = out.problem.empty() ? problem : out.problem;
            first += object.model.textures.size();
        }
    }
    return out;
}

}  // namespace

ActorData flameData() {
    return previewOf(stagekit::level::sceneOf(stagekit::stillFlame()), kFlameKey);
}

ActorData bakedData(std::vector<stagekit::RoomAssets> rooms, DonorPictures& donors) {
    ActorData out{.key = kBakedKey};
    MeshData& mesh = out.bodies.emplace_back().mesh;
    for (stagekit::RoomAssets& room : rooms) {
        for (auto& [name, model] : room.models) {
            std::erase_if(model.meshes, stagekit::isFlame);
            const std::size_t firstImage = mesh.images.size();
            const std::size_t firstMaterial = mesh.materials.size();
            mesh.add(model, {}, 0);
            std::ignore = donors.fill(mesh, firstImage, model);
            mesh.addRoomMoves(room, name, firstMaterial);
        }
    }
    out.bounds = mesh.bounds;
    return out;
}

std::shared_ptr<const ModelPreview> PreviewCache::load(
    const std::shared_ptr<const stagekit::level::CustomModel>& model) {
    std::shared_ptr<const ModelPreview>& preview = previews_[model->key];
    if (preview == nullptr || preview->source != model) {
        preview = std::make_shared<const ModelPreview>(previewOf(model, donors_));
    }
    return preview;
}

std::vector<std::shared_ptr<const ModelPreview>> PreviewCache::remakeDonors() {
    std::vector<std::shared_ptr<const ModelPreview>> out;
    for (auto& preview : std::views::values(previews_)) {
        if (std::ranges::any_of(preview->source->scene.objects, hasDonors,
                                &stagekit::SceneObject::model)) {
            preview = std::make_shared<const ModelPreview>(previewOf(preview->source, donors_));
            out.push_back(preview);
        }
    }
    return out;
}

}  // namespace stageforge
