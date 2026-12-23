#include "editor/animations.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

std::string stemOf(const std::string& path) { return fs::path(path).stem().string(); }

}  // namespace

void Animations::open(fs::path folder, Swaps swaps) {
    folder_ = std::move(folder);
    swaps_ = std::move(swaps);
    saved_ = swaps_;
    actors_.clear();
    loaded_.clear();
    motions_.clear();
    watched_.clear();
    ++revision_;
    for (const auto& [clip, swap] : swaps_) {
        load(clip);
    }
}

void Animations::load(const GameFile& clip) {
    const Swap& swap = swaps_.at(clip);
    if (!swap.source.starts_with(kGameSource)) {
        watched_[clip] = fileTime(fileOf(swap));
    }
    if (loader_.hasGame()) {
        loader_.loadSwap(clip, swap, folder_);
    }
}

fs::path Animations::fileOf(const Swap& swap) const { return folder_ / swap.source; }

void Animations::addActor(const ActorModel& model, const ActorData& data) {
    Actor& actor = actors_[data.key];
    actor.model = model;
    actor.defaultClip = data.clip;
    actor.clip = data.clip;
    if (const auto found = loaded_.find(actor.clip); found != loaded_.end()) {
        play_(data.key, found->second);
    }
}

void Animations::listClips(const ActorModel& model) {
    const auto found = actors_.find(model.key);
    if (found != actors_.end() && !found->second.requested) {
        found->second.requested = true;
        loader_.listClips(model);
    }
}

void Animations::setClipList(const ClipList& list) {
    if (const auto found = actors_.find(list.key); found != actors_.end()) {
        found->second.clips = list.clips;
        ++revision_;
    }
}

void Animations::setClip(const ClipLoaded& loaded) {
    // The clip may have been replaced or restored while it was loading.
    if (loaded.swapped != swaps_.contains(loaded.clip)) {
        return;
    }
    if (loaded.swapped) {
        loaded_[loaded.clip] = loaded.animation;
        motions_[loaded.clip] = loaded.motions;
    }
    for (const auto& [key, actor] : actors_) {
        if (actor.clip == loaded.clip) {
            play_(key, loaded.animation);
        }
    }
    ++revision_;
}

Animations::Actor& Animations::at(const std::string& key) {
    const auto found = actors_.find(key);
    if (found == actors_.end()) {
        stagekit::fail("this has no animations");
    }
    return found->second;
}

const Animations::Actor* Animations::find(const std::string& key) const {
    const auto found = actors_.find(key);
    return found != actors_.end() ? &found->second : nullptr;
}

void Animations::play(const std::string& key, const GameFile& clip) {
    at(key).clip = clip;
    ++revision_;
    if (const auto found = loaded_.find(clip); found != loaded_.end()) {
        play_(key, found->second);
    } else if (swaps_.contains(clip)) {
        load(clip);
    } else {
        loader_.loadClip(clip);
    }
}

void Animations::setSwap(const Actor& actor, const GameFile& clip, const std::string& source,
                         const std::string& motion) {
    swaps_[clip] = {loader_.bodyFile(actor.model), source, motion};
    loaded_.erase(clip);
    ++revision_;
    load(clip);
}

void Animations::replace(const std::string& key, const fs::path& file) {
    const GameFile& clip = at(key).clip;
    if (clip.empty()) {
        stagekit::fail("pick the animation to replace first");
    }
    loader_.importClip(key, clip, file, folder_);
}

void Animations::useFile(const ClipImported& imported) {
    if (const Actor* actor = find(imported.key)) {
        setSwap(*actor, imported.clip, imported.source);
    }
}

void Animations::chooseMotion(const std::string& key, const std::string& motion) {
    const Actor& actor = at(key);
    if (const auto found = swaps_.find(actor.clip); found != swaps_.end()) {
        setSwap(actor, actor.clip, found->second.source, motion);
    }
}

std::vector<std::string> Animations::motions(const GameFile& clip) const {
    const auto found = motions_.find(clip);
    return found != motions_.end() ? found->second : std::vector<std::string>();
}

void Animations::makeDefault(const std::string& key) {
    Actor& actor = at(key);
    if (actor.defaultClip.empty() || actor.clip == actor.defaultClip) {
        return;
    }
    std::string source = std::string(kGameSource) + actor.clip.path();
    std::string motion;
    if (const auto found = swaps_.find(actor.clip); found != swaps_.end()) {
        source = found->second.source;
        motion = found->second.motion;
    }
    actor.clip = actor.defaultClip;
    setSwap(actor, actor.clip, source, motion);
}

void Animations::restore(const std::string& key) {
    const GameFile& clip = at(key).clip;
    swaps_.erase(clip);
    loaded_.erase(clip);
    watched_.erase(clip);
    ++revision_;
    loader_.loadClip(clip);
}

std::optional<fs::path> Animations::edit(const std::string& key) {
    const Actor& actor = at(key);
    if (actor.clip.empty()) {
        stagekit::fail("pick the animation to edit first");
    }
    std::string name = stemOf(actor.clip.file);
    std::optional<stagekit::JointAnimation> edited;
    if (const auto found = swaps_.find(actor.clip); found != swaps_.end()) {
        const Swap& swap = found->second;
        if (swap.source.ends_with(".blend")) {
            return fileOf(swap);
        }
        const auto loaded = loaded_.find(actor.clip);
        if (loaded == loaded_.end()) {
            stagekit::fail("the animation is still loading");
        }
        edited = loaded->second;
        name += "_" + stemOf(swap.source) + "_" + swap.motion;
        std::ranges::replace_if(name, [](unsigned char c) { return std::isalnum(c) == 0; }, '_');
    }
    const std::string source = "animations/" + stemOf(actor.clip.archive) + "/" + name + ".blend";
    const fs::path file = folder_ / source;
    if (!fs::exists(file)) {
        loader_.makeBlend(actor.model, actor.clip, file, source, std::move(edited));
        return std::nullopt;
    }
    setSwap(actor, actor.clip, source);
    return file;
}

void Animations::watch() {
    for (const auto& [clip, seen] : watched_) {
        const auto now = fileTime(fileOf(swaps_.at(clip)));
        if (now && now != seen) {
            load(clip);
            return;
        }
    }
}

std::map<std::string, stagekit::Bytes> Animations::files() const {
    std::map<std::string, stagekit::Bytes> out;
    for (const auto& [clip, swap] : swaps_) {
        const auto found = loaded_.find(clip);
        if (found == loaded_.end()) {
            stagekit::fail("the animation {} {}", stemOf(clip.file),
                           loader_.hasGame() ? "is still loading or could not be read"
                                             : "needs the game disc");
        }
        out[clip.path().substr(1)] = found->second.write();
    }
    return out;
}

}  // namespace stageforge
