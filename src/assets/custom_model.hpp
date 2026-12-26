#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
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

inline constexpr const char* kFlameKey = "model:/flame";
inline constexpr const char* kBakedKey = "model:/baked";

[[nodiscard]] std::vector<stagekit::Lamp> lampsOf(const CustomModel& model, const Object& object);
[[nodiscard]] ActorData flameData();
[[nodiscard]] ActorData bakedData(std::vector<stagekit::RoomAssets> rooms);
[[nodiscard]] stagekit::Scene sceneOf(stagekit::Model model);

inline constexpr std::string_view kModelPrefix = "model:";

[[nodiscard]] std::string modelKey(const std::string& model);
[[nodiscard]] std::string modelKey(const Object& object);

class ModelCache {
public:
    [[nodiscard]] std::shared_ptr<const CustomModel> load(const std::filesystem::path& folder,
                                                          const Object& object);
    [[nodiscard]] std::shared_ptr<const CustomModel> load(const std::filesystem::path& file,
                                                          const std::string& model);

private:
    struct Entry {
        std::filesystem::file_time_type changed;
        std::shared_ptr<const CustomModel> model;
    };

    struct Paints {
        std::filesystem::path file;
        std::filesystem::file_time_type changed;
        std::shared_ptr<const stagekit::Look> look;
    };
    struct RoomEntry {
        std::filesystem::file_time_type changed;
        std::string looks;
        stagekit::Vec3 scale;
        RoomPlan plan;
        std::shared_ptr<const CustomModel> model;
    };
    struct LandEntry {
        std::shared_ptr<const Land> land;
        std::shared_ptr<const stagekit::Look> paints;
        std::shared_ptr<const CustomModel> model;
    };

    [[nodiscard]] std::shared_ptr<const CustomModel> loadFile(const std::filesystem::path& file,
                                                              const std::string& model);
    [[nodiscard]] std::shared_ptr<const stagekit::Look> paints(const std::filesystem::path& file);
    [[nodiscard]] std::shared_ptr<const CustomModel> loadLand(const std::filesystem::path& folder,
                                                              const Object& object);
    [[nodiscard]] std::shared_ptr<const CustomModel> loadRoom(const std::filesystem::path& folder,
                                                              const Object& object);

    std::mutex mutex_;
    std::map<std::pair<std::filesystem::path, std::string>, Entry> entries_;
    std::map<std::string, RoomEntry> rooms_;
    std::map<std::string, LandEntry> lands_;
    Paints paints_;
};

}  // namespace stageforge
