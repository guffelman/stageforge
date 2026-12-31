#pragma once

#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/model_name.hpp"
#include "assets/picture_key.hpp"
#include "stagekit/plugin/worlds.hpp"
#include "world/picture_table.hpp"

namespace stageforge {

inline constexpr std::size_t kPictureShare = 4;

class ModelTable {
public:
    enum class State : std::uint8_t { Unknown, Asked, Ready, Missing };
    struct Use {
        PictureId picture = 0;
        float span = 0;
    };
    struct Model {
        ModelName name;
        std::string key;
        State state = State::Unknown;
        stagekit::Bounds bounds;
        std::vector<stagekit::PlaceLamp> lamps;
        std::shared_ptr<const SolidShape> shape;
        std::size_t bytes = 0;
        std::size_t cost = 0;
        std::size_t pictureCost = 0;
        std::vector<PictureKey> pictures;
        std::vector<Use> streamed;
        std::size_t waiting = 0;
        float rank = std::numeric_limits<float>::infinity();
        float away = 0;
        bool isCover = false;
        std::uint64_t needed = 0;
        std::size_t firstStep = 0;

        [[nodiscard]] bool isComplete() const { return state == State::Ready && waiting == 0; }
        [[nodiscard]] bool settled() const { return isComplete() || state == State::Missing; }
        [[nodiscard]] bool isComing() const {
            return state == State::Asked || (state == State::Ready && waiting != 0);
        }
    };

    ModelId know(const stagekit::PlaceModel& model, const std::string& variation = {});
    ModelId know(const ModelName& name);
    void receive(const ActorData& data);
    void receive(const PictureRead& read);
    void miss(const std::string& key);
    [[nodiscard]] std::vector<std::string> evict(std::size_t limit);

    void setFirstStep(std::size_t step);
    void beginNeeds() {
        ++now_;
        needed_.clear();
    }
    void need(ModelId model, float rank, float away = 0, bool isCover = false) {
        Model& at = models_[model];
        at.rank = at.needed == now_ ? std::fmin(at.rank, rank) : rank;
        at.away = at.needed == now_ ? std::fmin(at.away, away) : away;
        at.isCover = isCover || (at.needed == now_ && at.isCover);
        if (at.needed != now_) {
            at.needed = now_;
            needed_.push_back(model);
        }
    }
    [[nodiscard]] std::vector<ModelName> takeWishes(std::size_t room, bool countsPictures = false);
    void needPictures(float finest, int mostPixels = kMostPixels);
    [[nodiscard]] std::size_t shapeRoom(std::size_t limit) const;
    [[nodiscard]] bool sharesRoom(std::size_t limit) const {
        return streamed_.demand() < limit / kPictureShare;
    }
    [[nodiscard]] std::vector<PictureOrder> planPictures(std::size_t limit);
    [[nodiscard]] bool wantsPictures() const { return streamed_.wantsPlan(); }

    [[nodiscard]] const Model& at(ModelId model) const { return models_[model]; }
    [[nodiscard]] const Model* find(std::string_view key) const;
    [[nodiscard]] const PictureTable& pictures() const { return streamed_; }
    [[nodiscard]] std::size_t bytes() const { return bytes_ + streamed_.bytes(); }
    [[nodiscard]] std::size_t ready() const { return held_.size(); }
    [[nodiscard]] bool isFull() const { return full_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Picture {
        std::size_t bytes = 0;
        std::size_t users = 0;
    };

    struct Place {
        float rank = 0;
        float away = 0;
        auto operator<=>(const Place&) const = default;
    };

    [[nodiscard]] Place placeOf(const Model& model) const;
    [[nodiscard]] Place turnOf(const Model& model) const;
    [[nodiscard]] std::size_t pictureDemand(const Model& model) const;
    [[nodiscard]] bool dropUnfit(std::vector<ModelId>& wished, std::size_t room,
                                 bool countsPictures) const;
    void hold(ModelId id, const ActorData& data);
    [[nodiscard]] ModelId idOf(const std::string& key);
    void release(ModelId id);
    struct Held {
        std::size_t bytes = 0;
        std::vector<PictureKey> pictures;
        std::vector<Use> streamed;
    };
    void release(ModelId id, const Held& held);
    [[nodiscard]] static Held takeHeld(Model& model);

    std::vector<Model> models_;
    std::unordered_map<std::string, ModelId> ids_;
    std::vector<ModelId> held_;
    std::vector<ModelId> needed_;
    std::vector<ModelId> asked_;
    std::map<PictureKey, Picture> pictures_;
    PictureTable streamed_;
    std::size_t bytes_ = 0;
    std::uint64_t now_ = 0;
    std::size_t firstStep_ = 0;
    unsigned revision_ = 0;
    bool full_ = false;
};

[[nodiscard]] std::size_t bytesOf(const ActorData& data);

}  // namespace stageforge
