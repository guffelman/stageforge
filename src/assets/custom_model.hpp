#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "scene/model_use.hpp"
#include "stagekit/import/scene.hpp"

namespace stageforge {

struct CustomModel {
    stagekit::Scene scene;
    ActorData data;
    stagekit::Collision shape;
    stagekit::Collision solid;

    [[nodiscard]] stagekit::Collision collision(ModelUse use) const;
};

inline constexpr std::string_view kModelPrefix = "model:";

[[nodiscard]] std::string modelKey(const std::string& model);

class ModelCache {
public:
    [[nodiscard]] std::shared_ptr<const CustomModel> load(const std::filesystem::path& file,
                                                          const std::string& model);

private:
    struct Entry {
        std::filesystem::file_time_type changed;
        std::shared_ptr<const CustomModel> model;
    };

    std::map<std::pair<std::filesystem::path, std::string>, Entry> entries_;
};

}  // namespace stageforge
