#include "assets/creature_files.hpp"

#include "stagekit/framework/creatures.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

CreatureCache::Files CreatureCache::load(const std::filesystem::path& folder,
                                         const std::string& model) {
    const std::scoped_lock lock(mutex_);
    const std::filesystem::path file = stagekit::newestVersion(folder / model);
    const auto changed = std::filesystem::last_write_time(file);
    Entry& entry = entries_[file];
    if (entry.files.empty() || entry.changed != changed) {
        entry = {changed, stagekit::creatureFiles(stagekit::creatureArchive(model),
                                                  stagekit::Creature::read(file))};
    }
    return entry.files;
}

void addCreatures(const std::filesystem::path& folder, const std::vector<Object>& objects,
                  CreatureCache& cache, std::map<std::string, stagekit::Bytes>& files) {
    for (const Object& object : objects) {
        if (object.isCreature()) {
            files.merge(cache.load(folder, object.model));
        }
    }
}

std::vector<stagekit::PlacedCreature> placedCreatures(const std::vector<Object>& objects) {
    std::vector<stagekit::PlacedCreature> out;
    for (const Object& object : objects) {
        if (object.isCreature()) {
            out.push_back({stagekit::creatureArchive(object.model), object.position,
                           object.angle[1], object.scale.y});
        }
    }
    return out;
}

}  // namespace stageforge
