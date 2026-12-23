#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "stagekit/import/scene.hpp"

namespace stageforge {

struct CustomModel {
    stagekit::Scene scene;
    ActorData data;
    stagekit::Collision collision;
    // How the game made a piece solid. Other models are as solid as they look.
    stagekit::Collision solid;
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
