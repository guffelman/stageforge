#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/actor_models.hpp"
#include "stagekit/level/custom_model.hpp"

namespace stageforge {

struct ModelPreview {
    std::shared_ptr<const stagekit::level::CustomModel> source;
    ActorData data;
};

inline constexpr const char* kFlameKey = "model:/flame";
inline constexpr const char* kBakedKey = "model:/baked";

[[nodiscard]] ActorData flameData();
[[nodiscard]] ActorData bakedData(std::vector<stagekit::RoomAssets> rooms);

using ModelPreviews = std::map<std::string, std::shared_ptr<const ModelPreview>>;

class PreviewCache {
public:
    [[nodiscard]] std::shared_ptr<const ModelPreview> load(
        const std::shared_ptr<const stagekit::level::CustomModel>& model);

private:
    ModelPreviews previews_;
};

}  // namespace stageforge
