#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "courage/level/swaps.hpp"
#include "scene/level.hpp"
#include "stagekit/import/file_time.hpp"

namespace stageforge {

class Animations {
public:
    struct Actor {
        ActorModel model;
        GameFile defaultClip;
        GameFile clip;
        std::vector<ClipInfo> clips;
        bool requested = false;
    };
    using Play = std::function<void(const std::string&, const stagekit::JointAnimation&)>;

    Animations(Loader& loader, Play play) : loader_(loader), play_(std::move(play)) {}

    void open(std::filesystem::path folder, Swaps swaps);
    void makeAgain();

    void addActor(const ActorModel& model, const ActorData& data);
    void setClipList(const ClipList& list);
    void setClip(const ClipLoaded& loaded);
    void useFile(const ClipImported& imported);
    void listClips(const ActorModel& model);

    void play(const std::string& key, const GameFile& clip);
    void replace(const std::string& key, const std::filesystem::path& file);
    void chooseMotion(const std::string& key, const std::string& motion);
    void makeDefault(const std::string& key);
    void restore(const std::string& key);
    void restoreDefault(const std::string& key);
    void setSwaps(Swaps swaps);
    [[nodiscard]] std::optional<std::filesystem::path> edit(const std::string& key);
    void watch();

    [[nodiscard]] const Actor* find(const std::string& key) const;
    [[nodiscard]] std::vector<std::string> motions(const GameFile& clip) const;
    [[nodiscard]] stagekit::Playback playback(const ClipInfo& clip) const;
    [[nodiscard]] const Swaps& swaps() const { return swaps_; }
    [[nodiscard]] std::map<std::string, stagekit::Bytes> files() const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] std::vector<std::string> savedFiles() const;
    [[nodiscard]] bool ready() const;
    [[nodiscard]] bool unsaved() const { return saved_ != swaps_; }
    void markSaved() { saved_ = swaps_; }

private:
    [[nodiscard]] Actor& at(const std::string& key);
    [[nodiscard]] std::filesystem::path fileOf(const Swap& swap) const;
    void setSwap(const Actor& actor, const GameFile& clip, const std::string& source,
                 const std::string& motion = {});
    void load(const GameFile& clip);
    void loadOriginal(const GameFile& clip);

    Loader& loader_;
    std::filesystem::path folder_;
    Play play_;
    std::map<std::string, Actor> actors_;
    Swaps swaps_;
    Swaps saved_;
    std::map<GameFile, stagekit::JointAnimation> loaded_;
    std::map<GameFile, std::vector<std::string>> motions_;
    std::map<GameFile, stagekit::FileTime> watched_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
