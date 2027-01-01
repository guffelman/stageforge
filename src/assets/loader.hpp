#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "assets/donor_pictures.hpp"
#include "assets/edited_files.hpp"
#include "assets/load_queue.hpp"
#include "assets/own_blend.hpp"
#include "assets/pack_pictures.hpp"
#include "assets/world_loader.hpp"
#include "scene/level.hpp"
#include "stagekit/plugin/formats.hpp"

namespace stageforge {

struct GameWork {
    stagekit::GameData& game;
    PieceSource& pieces;
    const std::string& stage;
    LoadQueue& queue;
    unsigned request;

    void send(LoadEvent event) const { queue.send(request, std::move(event)); }
    void announce(LoadEvent event) const { queue.announce(std::move(event)); }
};

class Loader {
public:
    using GameTask = std::function<void(const GameWork&)>;
    using DiscUsed = std::function<void(const std::string& problem)>;

    Loader(std::filesystem::path disc, const ActorModels& models, std::function<void()> wake,
           stagekit::Formats formats = {});
    ~Loader();
    Loader(const Loader&) = delete;
    Loader& operator=(const Loader&) = delete;

    void ask(std::string_view what, GameTask task);
    void askForProject(std::string_view what, GameTask task);
    [[noreturn]] void failUnbuilt(std::string_view what) const;
    void open(const std::string& stage);
    void openPlace(const PlaceName& name);
    void useDisc(const std::filesystem::path& disc, DiscUsed used);
    void openCustom(const std::filesystem::path& folder);
    void close();
    void afterWork(std::function<void()> done);
    void rebuild(const std::filesystem::path& folder, std::vector<Object> models);
    void buildAdded(const std::filesystem::path& folder, std::vector<Object> models,
                    level::RoomNumbers rooms);
    void draftModels(const std::filesystem::path& folder, std::vector<Object> objects);
    void bringModel(const std::filesystem::path& folder, const std::filesystem::path& file);
    void openOwnBlend(const std::filesystem::path& folder, Surroundings around);
    void requestModels(const std::vector<Object>& objects);
    void setOwnFiles(const std::filesystem::path& folder);
    void requestBaked(const std::string& stage);
    void readCreature(const std::filesystem::path& file);
    void requestFile(const std::string& key, const std::string& archive, std::size_t entry);
    void setEdits(const std::filesystem::path& root, const ModelEdits& edits, unsigned request);
    void setPacks(std::vector<std::filesystem::path> folders);
    void makeLooks(std::string items, const std::filesystem::path& assets, unsigned made);
    void makeSound(const std::string& name, const std::optional<SoundEdit>& edit,
                   const std::filesystem::path& root);
    void copyPack(const std::filesystem::path& root, const std::filesystem::path& from);
    void convert(const std::filesystem::path& from, const std::filesystem::path& to);
    void openModel(const GameFile& file, const std::filesystem::path& previews);
    void openPaint(const GameFile& file, const ModelEdit& edit, const std::filesystem::path& root);
    void draftPaint(std::shared_ptr<const PaintBase> base, SharedPaint paint, PaintView view);
    void listArrivals(const std::string& stage, const std::filesystem::path& folder);
    [[nodiscard]] GameFile bodyFile(const ActorModel& model) const;
    [[nodiscard]] bool claim(const std::string& key) { return queue_.claim(key, queue_.request()); }
    [[nodiscard]] bool hasGame() const { return hasGame_; }
    [[nodiscard]] unsigned openings() const { return queue_.request(); }
    [[nodiscard]] std::vector<LoadEvent> takeEvents();
    [[nodiscard]] bool busy() { return !listed_ || queue_.busy() || worlds_.busy(); }
    [[nodiscard]] WorldLoader& worlds() { return worlds_; }

    [[nodiscard]] level::StageCache& cache() { return cache_; }

private:
    struct OpenedDisc {
        std::unique_ptr<stagekit::GameData> game;
        std::unique_ptr<PieceSource> pieces;
        StageList stages;
        SoundList sounds;
        EffectsRead effects;
    };

    [[nodiscard]] LoadQueue::Task withGame(std::string_view what, GameTask task);
    void run(const std::filesystem::path& disc);
    [[nodiscard]] OpenedDisc readDisc(const std::filesystem::path& disc);
    void useGame(OpenedDisc opened);
    void openDisc(const std::filesystem::path& disc);
    void changeDisc(const std::filesystem::path& disc, unsigned request);
    void loadStage(const std::string& stage, unsigned request);
    void loadCustomStage(const std::filesystem::path& folder,
                         const std::optional<std::vector<Object>>& models, unsigned request);
    [[nodiscard]] Scene readScene(const std::string& stage, const std::filesystem::path& folder);
    void showAround(const std::filesystem::path& folder, const Surroundings& around,
                    const std::filesystem::path& blend);
    void loadPlants(unsigned request);
    void loadActors(const Scene& scene, unsigned request);
    void loadModel(const ActorModel& model, unsigned request);
    void applyEdits(unsigned request);
    void applyPacks(unsigned request);
    void showAgain(unsigned request);
    void tellPackProblems(unsigned request);
    void sendRoom(unsigned room, unsigned request);
    void sendSky(unsigned request);
    void sendBaked(unsigned request);
    void startStage();
    template <typename Shown>
    void sendPainted(unsigned request, Shown shown);
    void reloadUsers(const GameFile& file, unsigned request);
    void sendAsset(unsigned request);
    void listAssets();
    [[nodiscard]] bool listActors();
    [[nodiscard]] bool listModels();
    void attempt(unsigned request, const std::string& what, const std::function<void()>& load);

    const ActorModels& actorModels_;
    stagekit::Formats formats_;
    LoadQueue queue_;
    WorldLoader worlds_;
    std::atomic<bool> hasGame_;
    std::atomic<bool> listed_ = false;
    bool actorsListed_ = false;
    EditedFiles edits_;
    PackPictures packs_;
    DonorPictures donors_{packs_};
    std::string requestedStage_;

    std::unique_ptr<stagekit::GameData> game_;
    std::unique_ptr<PieceSource> pieces_;
    std::filesystem::path ownFiles_;
    std::string stage_;
    std::string baked_;
    std::map<std::string, ActorModel> shown_;
    std::map<unsigned, stagekit::Placement> rooms_;
    GameFile asset_;
    std::filesystem::path previews_;
    level::StageCache cache_;
    StagePreviews stagePreviews_{donors_};
    std::thread thread_;
};

}  // namespace stageforge
