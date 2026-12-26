#include "play/other_mods.hpp"

#include <algorithm>
#include <utility>

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::chrono::milliseconds kLookEvery{400};

}  // namespace

std::vector<fs::path> OtherMods::inUse() const {
    std::vector<fs::path> out;
    for (const auto& [folder, on] : mods_) {
        if (on) {
            out.push_back(folder);
        }
    }
    return out;
}

void OtherMods::set(std::vector<OtherMod> mods, bool restartsGame) {
    mods_ = std::move(mods);
    restartsGame_ = restartsGame;
    changed_ = optionsChanged_ = false;
    ++revision_;
}

void OtherMods::add(const fs::path& folder) {
    if (std::ranges::find(mods_, folder, &OtherMod::folder) == mods_.end()) {
        mods_.push_back({folder});
        ++revision_;
    }
}

void OtherMods::remove(const fs::path& folder) {
    std::erase_if(mods_, [&](const OtherMod& mod) { return mod.folder == folder; });
    ++revision_;
}

void OtherMods::setOn(const fs::path& folder, bool on) {
    const auto mod = std::ranges::find(mods_, folder, &OtherMod::folder);
    if (mod != mods_.end()) {
        mod->on = on;
        ++revision_;
    }
}

void OtherMods::setRestartsGame(bool on) {
    restartsGame_ = on;
    ++revision_;
}

OtherMods::FileTimes OtherMods::readTimes(const stagekit::IFramework& framework) const {
    FileTimes out;
    for (const fs::path& folder : inUse()) {
        if (!fs::is_directory(folder)) {
            continue;
        }
        for (const fs::path& name : framework.modFiles(folder)) {
            const fs::path file = folder / name;
            std::error_code gone;
            const auto time = fs::last_write_time(file, gone);
            if (!gone) {
                out.emplace_back(file, time);
            }
        }
    }
    std::ranges::sort(out);
    return out;
}

void OtherMods::noteLoaded(const stagekit::IFramework& framework) {
    loaded_ = seen_ = readTimes(framework);
    changed_ = optionsChanged_ = false;
    ++revision_;
}

void OtherMods::noteOptions() {
    optionsChanged_ = true;
    ++revision_;
}

void OtherMods::watch(const stagekit::IFramework& framework) {
    const auto now = Clock::now();
    if (now - looked_ < kLookEvery) {
        return;
    }
    looked_ = now;
    FileTimes times = readTimes(framework);
    const bool settled = times == seen_;
    seen_ = std::move(times);
    if (settled && changed_ != (seen_ != loaded_)) {
        changed_ = !changed_;
        ++revision_;
    }
}

}  // namespace stageforge
