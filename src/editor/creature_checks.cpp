#include "editor/creature_checks.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <format>
#include <iterator>
#include <ranges>
#include <utility>
#include <variant>

#include "courage/level/creature_check.hpp"
#include "stagekit/import/creature.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

bool isNumber(const std::string& sound) {
    return std::ranges::all_of(sound,
                               [](unsigned char letter) { return std::isdigit(letter) != 0; });
}

void addMissing(const std::vector<stagekit::SoundMoment>& moments,
                const std::set<std::string>& known, std::vector<std::string>& out) {
    for (const stagekit::SoundMoment& moment : moments) {
        for (const std::string& sound : moment.sounds) {
            if (!isNumber(sound) && !known.contains(sound)) {
                out.push_back(std::format("Plays the sound {} at {}, but that sound is gone", sound,
                                          moment.name));
            }
        }
    }
}

}  // namespace

stagekit::CreatureMoves creatureMoves(const fs::path& stage, const stagekit::Extensions& extensions,
                                      const std::string& script,
                                      const stagekit::ScriptValues& values) {
    if (script.empty()) {
        return {};
    }
    const std::string text = stagekit::readText(extensions.script(stage, script));
    stagekit::CreatureMoves moves = stagekit::readMoves(text, extensions.reader());
    if (const auto found = values.find("reach"); found != values.end()) {
        moves.reach = static_cast<float>(std::get<double>(found->second));
    }
    return moves;
}

std::vector<stagekit::SoundMoment> creatureSounds(const fs::path& stage,
                                                  const stagekit::Extensions& extensions,
                                                  const std::string& script) {
    if (script.empty()) {
        return {};
    }
    return stagekit::readSounds(stagekit::readText(extensions.script(stage, script)),
                                extensions.reader());
}

CreatureReport CreatureChecks::check(const Task& task, const Subject& subject) {
    try {
        const stagekit::CreatureMoves moves =
            creatureMoves(task.stage, task.extensions, subject.script, subject.values);
        const auto creature = stagekit::Creature::read(stagekit::newestVersion(subject.model));
        CreatureReport out{level::creatureProblems(creature, moves, subject.scale), {}};
        addMissing(creatureSounds(task.stage, task.extensions, subject.script), task.sounds,
                   out.problems);
        std::ranges::copy(std::views::keys(creature.motions), std::back_inserter(out.clips));
        return out;
    } catch (const std::exception& error) {
        return {{std::format("Could not be checked: {}", error.what())}, {}};
    }
}

CreatureReports CreatureChecks::checkAll(const Task& task) {
    CreatureReports out;
    std::vector<std::pair<Subject, CreatureReport>> done;
    for (const auto& [id, subject] : task.subjects) {
        auto same = std::ranges::find(done, subject, &decltype(done)::value_type::first);
        if (same == done.end()) {
            done.emplace_back(subject, check(task, subject));
            same = std::prev(done.end());
        }
        out[id] = same->second;
    }
    return out;
}

void CreatureChecks::watch(const Scene& scene, const fs::path& stage,
                           const stagekit::Extensions& extensions, unsigned files,
                           std::set<std::string> sounds) {
    if (checking_.valid()) {
        if (checking_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return;
        }
        reports_ = checking_.get();
        ++revision_;
    }
    Task now{stage, extensions, files, std::move(sounds), {}};
    for (const auto& [id, object] : scene.objects()) {
        if (object.isCreature()) {
            const fs::path model = stage / object.model;
            now.subjects[id] = {model, stagekit::fileTime(model), object.script,
                                object.scriptValues, object.scale.y};
        }
    }
    if (now != task_) {
        task_ = std::move(now);
        checking_ = std::async(std::launch::async, checkAll, task_);
    }
}

}  // namespace stageforge
