#include "assets/model_preview.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/stage/flames.hpp"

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

}  // namespace

ActorData flameData() {
    return previewOf(stagekit::level::sceneOf(stagekit::stillFlame()), kFlameKey);
}

ActorData bakedData(std::vector<stagekit::RoomAssets> rooms) {
    ActorData out{.key = kBakedKey};
    MeshData& mesh = out.bodies.emplace_back().mesh;
    for (stagekit::RoomAssets& room : rooms) {
        for (auto& [name, model] : room.models) {
            std::erase_if(model.meshes, stagekit::isFlame);
            mesh.add(model, {}, 0);
        }
    }
    out.bounds = mesh.bounds;
    return out;
}

std::shared_ptr<const ModelPreview> PreviewCache::load(
    const std::shared_ptr<const stagekit::level::CustomModel>& model) {
    std::shared_ptr<const ModelPreview>& preview = previews_[model->key];
    if (preview == nullptr || preview->source != model) {
        preview = std::make_shared<const ModelPreview>(
            ModelPreview{model, previewOf(model->scene, model->key)});
    }
    return preview;
}

}  // namespace stageforge
