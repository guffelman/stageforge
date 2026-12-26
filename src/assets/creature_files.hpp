#pragma once

#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "scene/scene.hpp"
#include "stagekit/framework/mod.hpp"

namespace stageforge {

class CreatureCache {
public:
    using Files = std::map<std::string, stagekit::Bytes>;

    [[nodiscard]] Files load(const std::filesystem::path& folder, const std::string& model);

private:
    struct Entry {
        std::filesystem::file_time_type changed;
        Files files;
    };

    std::mutex mutex_;
    std::map<std::filesystem::path, Entry> entries_;
};

void addCreatures(const std::filesystem::path& folder, const std::vector<Object>& objects,
                  CreatureCache& cache, std::map<std::string, stagekit::Bytes>& files);
[[nodiscard]] std::vector<stagekit::PlacedCreature> placedCreatures(
    const std::vector<Object>& objects);

}  // namespace stageforge
