#pragma once

#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "assets/load_queue.hpp"

namespace stageforge {

class Loader {
public:
    Loader(std::filesystem::path disc, const ActorModels& models, std::function<void()> wake);
    ~Loader();
    Loader(const Loader&) = delete;
    Loader& operator=(const Loader&) = delete;

    void open(const std::string& stage);
    void openCustom(const std::filesystem::path& folder);
    void rebuild(const std::filesystem::path& folder, std::vector<Object> models);
    void draftModel(const std::filesystem::path& folder, const Object& object);
    void requestModels(const std::vector<Object>& objects);
    void listClips(const ActorModel& model);
    void loadClip(const GameFile& clip);
    void loadSwap(const GameFile& clip, const Swap& swap, const std::filesystem::path& folder);
    void makeBlend(const ActorModel& model, const GameFile& clip, const std::filesystem::path& file,
                   const std::string& source, std::optional<stagekit::JointAnimation> animation);
    void importClip(const std::string& key, const GameFile& clip, const std::filesystem::path& file,
                    const std::filesystem::path& folder);
    void listArrivals(const std::string& stage, const std::filesystem::path& folder);
    void pickPiece(const Ray& ray, std::set<unsigned> rooms, std::shared_ptr<Piece> choice);
    void takeSky(const std::string& stage, const std::filesystem::path& folder);
    void makePiece(const Piece& piece, const std::filesystem::path& file);
    void drawPiece(const Piece& piece, const std::filesystem::path& picture);
    [[nodiscard]] GameFile bodyFile(const ActorModel& model) const;
    [[nodiscard]] bool claim(const std::string& key) { return queue_.claim(key, queue_.request()); }
    [[nodiscard]] bool hasGame() const { return hasGame_; }
    [[nodiscard]] std::vector<LoadEvent> takeEvents() { return queue_.takeEvents(); }
    [[nodiscard]] bool busy() { return !actorsListed_ || queue_.busy(); }

private:
    void run(const std::filesystem::path& disc);
    void openDisc(const std::filesystem::path& disc);
    void loadStage(const std::string& stage, unsigned request);
    void loadCustomStage(const std::filesystem::path& folder,
                         const std::optional<std::vector<Object>>& models, unsigned request);
    [[nodiscard]] Scene readScene(const std::string& stage, const std::filesystem::path& folder);
    void loadActors(const Scene& scene, unsigned request);
    void loadModel(const ActorModel& model, unsigned request);
    void listActors();
    void attempt(unsigned request, const std::string& what, const std::function<void()>& load);
    void addGameTask(std::string_view what, LoadQueue::Task task);
    void addClipTask(LoadQueue::Task task);
    void addPieceTask(LoadQueue::Task task);

    const ActorModels& actorModels_;
    LoadQueue queue_;
    std::atomic<bool> hasGame_;
    std::atomic<bool> actorsListed_ = false;
    std::string requestedStage_;

    std::unique_ptr<stagekit::GameData> game_;
    std::unique_ptr<PieceSource> pieces_;
    std::string stage_;
    StageCache cache_;
    std::thread thread_;
};

}  // namespace stageforge
