#include "world/model_table.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "assets/corner_pack.hpp"
#include "scene/place.hpp"

namespace stageforge {
namespace {

constexpr float kWorthMore = 1.5F;
constexpr float kCoverRank = 1;
constexpr std::size_t kFullTenths = 9;

std::size_t bytesOf(const stagekit::Image& image) {
    return image.pixels.size() * sizeof(stagekit::Color) * 4 / 3;
}

std::size_t shapeBytes(const ActorData& data) {
    std::size_t out = data.shape != nullptr ? data.shape->bytes() : 0;
    for (const ActorBody& body : data.bodies) {
        out += drawnBytes(body.mesh);
    }
    return out;
}

}  // namespace

std::size_t bytesOf(const ActorData& data) {
    std::size_t out = shapeBytes(data);
    for (const ActorBody& body : data.bodies) {
        for (const stagekit::Image& image : body.mesh.images) {
            out += bytesOf(image);
        }
    }
    return out;
}

void ModelTable::hold(ModelId id, const ActorData& data) {
    Model& model = models_[id];
    const std::size_t before = bytes_;
    model.bytes = shapeBytes(data);
    bytes_ += model.bytes;
    for (const ActorBody& body : data.bodies) {
        for (std::size_t index = 0; index < body.mesh.images.size(); ++index) {
            if (isStreamed(body.mesh, index)) {
                const PictureSource& source = body.mesh.sources[index];
                const PictureId picture =
                    streamed_.hold(source.key, body.mesh.exactImages.contains(index), id);
                model.streamed.push_back({picture, source.span});
                model.waiting += streamed_.isShown(picture) ? 0 : 1;
                continue;
            }
            const PictureKey& key = model.pictures.emplace_back(pictureKey(body.mesh, index));
            Picture& picture = pictures_[key];
            if (picture.users++ == 0) {
                picture.bytes = bytesOf(body.mesh.images[index]);
                bytes_ += picture.bytes;
            }
        }
    }
    model.cost = std::max(model.cost, bytes_ - before);
}

void ModelTable::release(ModelId id) {
    Model& model = models_[id];
    model.waiting = 0;
    if (!model.streamed.empty()) {
        model.pictureCost = pictureDemand(model);
    }
    release(id, takeHeld(model));
}

ModelTable::Held ModelTable::takeHeld(Model& model) {
    return {std::exchange(model.bytes, 0), std::exchange(model.pictures, {}),
            std::exchange(model.streamed, {})};
}

void ModelTable::release(ModelId id, const Held& held) {
    for (const Use& use : held.streamed) {
        streamed_.release(use.picture, id);
    }
    bytes_ -= held.bytes;
    for (const PictureKey& key : held.pictures) {
        const auto found = pictures_.find(key);
        if (--found->second.users == 0) {
            bytes_ -= found->second.bytes;
            pictures_.erase(found);
        }
    }
}

ModelId ModelTable::know(const ModelName& name) {
    const std::string key = keyOf(name);
    const auto [found, isNew] = ids_.try_emplace(key, static_cast<ModelId>(models_.size()));
    if (isNew) {
        models_.push_back({.name = name, .key = key});
    }
    return found->second;
}

ModelId ModelTable::idOf(const std::string& key) {
    const auto found = ids_.find(key);
    return found != ids_.end() ? found->second : know(ModelName{key, {}});
}

ModelId ModelTable::know(const stagekit::PlaceModel& model, const std::string& variation) {
    const ModelId out = know(ModelName{model.id, variation});
    Model& at = models_[out];
    if (at.bounds.empty() && !model.bounds.empty()) {
        at.bounds = {model.bounds.low * kUnitsPerMeter, model.bounds.high * kUnitsPerMeter};
        at.lamps = model.lamps;
        if (!model.readable && at.state == State::Unknown) {
            at.state = State::Missing;
        }
    }
    return out;
}

const ModelTable::Model* ModelTable::find(std::string_view key) const {
    const auto found = ids_.find(std::string(key));
    return found != ids_.end() ? &models_[found->second] : nullptr;
}

void ModelTable::receive(const ActorData& data) {
    const ModelId id = idOf(data.key);
    Model& model = models_[id];
    if (model.state != State::Ready) {
        held_.push_back(id);
    }
    const Held old = takeHeld(model);
    if (model.firstStep != data.firstStep) {
        model.cost = 0;
    }
    model.firstStep = data.firstStep;
    model.waiting = 0;
    hold(id, data);
    release(id, old);
    model.shape = data.shape;
    model.state = State::Ready;
    if (model.bounds.empty()) {
        model.bounds = data.bounds;
    }
    ++revision_;
}

void ModelTable::receive(const PictureRead& read) {
    for (const ModelId user : streamed_.receive(read)) {
        if (--models_[user].waiting == 0) {
            ++revision_;
        }
    }
}

void ModelTable::needPictures(float finest, int mostPixels) {
    streamed_.beginNeeds(mostPixels);
    for (const ModelId id : held_) {
        const Model& model = models_[id];
        if (model.needed != now_) {
            continue;
        }
        const float pixel = stagekit::length(model.bounds.size()) * model.away * finest;
        for (const auto& [picture, span] : model.streamed) {
            streamed_.need(picture, span, pixel, model.rank);
        }
    }
}

std::size_t ModelTable::shapeRoom(std::size_t limit) const {
    return limit - std::min(streamed_.demand(), limit / kPictureShare);
}

std::vector<PictureOrder> ModelTable::planPictures(std::size_t limit) {
    return streamed_.plan(limit - std::min(bytes_, limit));
}

void ModelTable::setFirstStep(std::size_t step) {
    if (std::exchange(firstStep_, step) == step) {
        return;
    }
    for (Model& model : models_) {
        if (model.state != State::Ready) {
            model.cost = 0;
        }
    }
}

void ModelTable::miss(const std::string& key) {
    Model& model = models_[idOf(key)];
    if (model.state == State::Ready) {
        model.firstStep = firstStep_;
        return;
    }
    model.state = State::Missing;
    ++revision_;
}

ModelTable::Place ModelTable::placeOf(const Model& model) const {
    return model.needed == now_ ? Place{model.rank, model.away} : Place{Model{}.rank, 0};
}

ModelTable::Place ModelTable::turnOf(const Model& model) const {
    Place out = placeOf(model);
    if (model.isCover) {
        out.rank = std::fmin(out.rank, kCoverRank);
    }
    return out;
}

std::size_t ModelTable::pictureDemand(const Model& model) const {
    std::size_t out = 0;
    for (const Use& use : model.streamed) {
        out += streamed_.demandOfOne(use.picture);
    }
    return out;
}

bool ModelTable::dropUnfit(std::vector<ModelId>& wished, std::size_t room,
                           bool countsPictures) const {
    std::vector<std::pair<Place, std::size_t>> held;
    std::size_t behind = 0;
    for (const ModelId id : held_) {
        const Model& model = models_[id];
        held.emplace_back(placeOf(model), model.cost + (countsPictures ? pictureDemand(model) : 0));
        behind += held.back().second;
    }
    std::ranges::sort(held);
    auto next = held.begin();
    std::size_t used = bytes_;
    return std::erase_if(wished, [&](ModelId id) {
               const Model& model = models_[id];
               for (; next != held.end() && next->first <= placeOf(model); ++next) {
                   behind -= next->second;
               }
               const std::size_t after =
                   used + model.cost + (countsPictures ? model.pictureCost : 0);
               if (model.cost > 0 && after > room + behind) {
                   return true;
               }
               used = after;
               return false;
           }) > 0;
}

std::vector<ModelName> ModelTable::takeWishes(std::size_t room, bool countsPictures) {
    for (const ModelId id : asked_) {
        if (models_[id].state == State::Asked) {
            models_[id].state = State::Unknown;
        }
    }
    asked_.clear();
    std::vector<ModelId> wished;
    std::vector<ModelId> renewed;
    for (const ModelId id : needed_) {
        const Model& model = models_[id];
        if (model.state == State::Unknown) {
            wished.push_back(id);
        } else if (model.state == State::Ready && model.firstStep != firstStep_) {
            renewed.push_back(id);
        }
    }
    const auto byPlace = [&](ModelId id) { return placeOf(models_[id]); };
    std::ranges::sort(wished, {}, byPlace);
    std::ranges::sort(renewed, {}, byPlace);
    full_ = false;
    const bool isTight = bytes_ >= room / 10 * kFullTenths;
    if (isTight) {
        float least = 0;
        for (const ModelId id : held_) {
            least = std::fmax(least, placeOf(models_[id]).rank);
        }
        full_ = std::erase_if(
                    wished, [&](ModelId id) { return models_[id].rank * kWorthMore >= least; }) > 0;
    }
    full_ = dropUnfit(wished, room, countsPictures) || full_;
    if (!isTight) {
        std::ranges::sort(wished, {}, [&](ModelId id) { return turnOf(models_[id]); });
    }
    std::vector<ModelName> out;
    for (const ModelId id : wished) {
        models_[id].state = State::Asked;
        asked_.push_back(id);
        out.push_back(models_[id].name);
    }
    std::ranges::transform(renewed, std::back_inserter(out),
                           [&](ModelId id) { return models_[id].name; });
    return out;
}

std::vector<std::string> ModelTable::evict(std::size_t limit) {
    std::vector<std::string> out;
    if (bytes_ <= limit) {
        return out;
    }
    const auto worth = [&](ModelId id) {
        const Model& model = models_[id];
        return std::pair(placeOf(model),
                         model.needed == now_ ? std::uint64_t{0} : now_ - model.needed);
    };
    std::ranges::sort(held_, {}, worth);
    while (bytes_ > limit && !held_.empty()) {
        const ModelId id = held_.back();
        held_.pop_back();
        release(id);
        Model& model = models_[id];
        model.shape.reset();
        model.state = State::Unknown;
        out.push_back(model.key);
    }
    ++revision_;
    return out;
}

}  // namespace stageforge
