#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "scene/level.hpp"

namespace stageforge {

class TakenObjects {
public:
    struct Taken {
        ObjectId object = 0;
        std::string region;
    };

    void add(const Object& stock) {
        objects_.insert_or_assign(stock.prop->id, Taken{stock.id, stock.prop->region});
        ++revision_;
    }
    void forget(const std::string& id) {
        objects_.erase(id);
        ++revision_;
    }
    void clear() {
        objects_.clear();
        ++revision_;
    }

    [[nodiscard]] std::optional<ObjectId> find(std::string_view id) const {
        const auto found = objects_.find(id);
        return found != objects_.end() ? std::optional(found->second.object) : std::nullopt;
    }
    [[nodiscard]] const std::map<std::string, Taken, std::less<>>& objects() const {
        return objects_;
    }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    std::map<std::string, Taken, std::less<>> objects_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
