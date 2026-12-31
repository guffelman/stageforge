#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace stageforge {

template <typename Id>
class KeepOrder {
public:
    struct Price {
        double seconds = 0;
        std::size_t bytes = 0;
    };

    void keep(const Id& id, const Price& price) {
        drop(id);
        bytes_ += price.bytes;
        const auto at = entries_.emplace(id, Entry{price, worthOf(price)}).first;
        order_.emplace(at->second.worth, id);
    }

    void use(const Id& id) {
        const auto found = entries_.find(id);
        if (found == entries_.end()) {
            return;
        }
        order_.erase({found->second.worth, id});
        found->second.worth = worthOf(found->second.price);
        order_.emplace(found->second.worth, id);
    }

    void drop(const Id& id) {
        const auto found = entries_.find(id);
        if (found == entries_.end()) {
            return;
        }
        order_.erase({found->second.worth, id});
        bytes_ -= found->second.price.bytes;
        entries_.erase(found);
    }

    [[nodiscard]] std::optional<Id> takeLeast() {
        if (order_.empty()) {
            return std::nullopt;
        }
        const auto [worth, id] = *order_.begin();
        floor_ = worth;
        drop(id);
        return id;
    }

    [[nodiscard]] std::size_t bytes() const { return bytes_; }

private:
    static constexpr double kEachRead = 0.001;

    struct Entry {
        Price price;
        double worth = 0;
    };

    [[nodiscard]] double worthOf(const Price& price) const {
        return floor_ + (kEachRead + price.seconds) / static_cast<double>(price.bytes);
    }

    std::map<Id, Entry> entries_;
    std::set<std::pair<double, Id>> order_;
    double floor_ = 0;
    std::size_t bytes_ = 0;
};

}  // namespace stageforge
