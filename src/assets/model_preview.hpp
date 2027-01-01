#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/donor_pictures.hpp"
#include "courage/level/custom_model.hpp"

namespace stageforge {

struct ModelPreview {
    std::shared_ptr<const stagekit::level::CustomModel> source;
    ActorData data;
    std::string problem;
};

inline constexpr const char* kFlameKey = "model:/flame";
inline constexpr const char* kBakedKey = "model:/baked";

[[nodiscard]] ActorData flameData();
[[nodiscard]] ActorData bakedData(std::vector<stagekit::RoomAssets> rooms, DonorPictures& donors);

using ModelPreviews = std::map<std::string, std::shared_ptr<const ModelPreview>>;

class PreviewCache {
public:
    explicit PreviewCache(DonorPictures& donors) : donors_(donors) {}

    [[nodiscard]] std::shared_ptr<const ModelPreview> load(
        const std::shared_ptr<const stagekit::level::CustomModel>& model);
    [[nodiscard]] std::vector<std::shared_ptr<const ModelPreview>> remakeDonors();

private:
    DonorPictures& donors_;
    ModelPreviews previews_;
};

}  // namespace stageforge
