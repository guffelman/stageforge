#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "assets/custom_stage.hpp"
#include "stagekit/stage/room.hpp"

namespace stageforge {

struct AddedModels {
    std::map<unsigned, stagekit::Room> rooms;
    std::map<std::string, std::shared_ptr<const CustomModel>> models;
    std::map<unsigned, MeshData> solids;
    std::vector<std::string> problems;
    FileTimes times;
};

using RoomNumbers = std::vector<std::optional<unsigned>>;

[[nodiscard]] RoomNumbers roomNumbers(const Scene& scene);
[[nodiscard]] AddedModels buildAdded(const std::filesystem::path& folder,
                                     const std::vector<Object>& objects, const RoomNumbers& rooms,
                                     ModelCache& cache);
void addRooms(const AddedModels& added, const Scene& scene,
              std::map<std::string, stagekit::Bytes>& files);

}  // namespace stageforge
