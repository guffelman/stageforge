#include "scene/actor_catalogue.hpp"

#include <algorithm>
#include <map>

#include "courage/game/actor_settings.hpp"
#include "courage/level/game_stage.hpp"
#include "courage/stage/actors.hpp"
#include "scene/level.hpp"

namespace stageforge {
namespace {

struct Setup {
    std::size_t uses = 0;
    Object sample;
};

struct Usage {
    std::size_t uses = 0;
    std::map<std::pair<std::uint32_t, std::array<std::int16_t, 3>>, Setup> setups;
};

Object asNew(Object object) {
    const auto& known = stagekit::ActorSettings::known();
    known.writeFresh(object.name, object.params, object.angle);
    for (const stagekit::ActorSetting& setting : known.of(object.name)) {
        if (setting.kind == "talk") {
            setting.write(object.params, object.angle, setting.unset());
        }
    }
    return object;
}

}  // namespace

std::optional<std::vector<ActorEntry>> actorCatalogue(stagekit::Disc& disc,
                                                      const std::function<bool()>& stopped) {
    std::map<std::string, Usage> usages;
    for (const std::string& stage : level::stageNames(disc)) {
        if (stopped()) {
            return std::nullopt;
        }
        const Scene scene = level::openStage(disc, stage);
        for (const auto& [id, object] : scene.objects()) {
            if (object.isSpawn() || object.isExitRow() || object.isPathPoint()) {
                continue;
            }
            Usage& usage = usages[object.name];
            Setup& setup = usage.setups[{object.params, {object.angle[0], 0, object.angle[2]}}];
            setup.sample = object;
            ++setup.uses;
            ++usage.uses;
        }
    }
    std::vector<ActorEntry> out;
    for (const auto& [name, usage] : usages) {
        const auto common = std::ranges::max_element(
            usage.setups, {}, [](const auto& entry) { return entry.second.uses; });
        out.push_back({asNew(common->second.sample), usage.uses});
    }
    return out;
}

std::vector<ActorEntry> knownActors() {
    std::vector<ActorEntry> out;
    for (const std::string_view name : stagekit::actorNames()) {
        ActorEntry entry;
        entry.sample.name = name;
        out.push_back(std::move(entry));
    }
    return out;
}

}  // namespace stageforge
