#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "scene/place.hpp"
#include "stagekit/utility/bytes.hpp"
#include "world/errands.hpp"
#include "world/world_info.hpp"

namespace stageforge {

struct ModelUses {
    std::uint32_t count = 0;
    std::vector<RegionId> regions;
};

class UsageIndex {
public:
    enum class State : std::uint8_t { Idle, Reading, Ready };
    struct TextHash {
        using is_transparent = void;
        std::size_t operator()(std::string_view text) const {
            return std::hash<std::string_view>()(text);
        }
    };
    using Table = std::unordered_map<std::string, ModelUses, TextHash, std::equal_to<>>;

    struct Part {
        Table table;
        std::size_t unread = 0;
    };

    explicit UsageIndex(IErrands& errands) : errands_(errands) {}

    void open(std::shared_ptr<const OpenPlace> place, std::filesystem::path file);
    void close();
    void start();
    void stop();

    [[nodiscard]] const ModelUses* find(std::string_view model) const;
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] std::size_t done() const { return done_; }
    [[nodiscard]] std::size_t total() const;
    [[nodiscard]] std::size_t unread() const { return unread_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void load();
    void readMore();
    void add(Part part, std::size_t regions);
    void finish();

    IErrands& errands_;
    std::shared_ptr<const OpenPlace> place_;
    std::filesystem::path file_;
    std::shared_ptr<Table> table_ = std::make_shared<Table>();
    State state_ = State::Idle;
    bool looked_ = false;
    bool isLoading_ = false;
    std::size_t next_ = 0;
    std::size_t done_ = 0;
    std::size_t unread_ = 0;
    std::size_t running_ = 0;
    unsigned revision_ = 0;
};

[[nodiscard]] stagekit::Bytes toBytes(const UsageIndex::Table& table);
[[nodiscard]] UsageIndex::Table readUsage(stagekit::ByteView data, std::size_t regions);

}  // namespace stageforge
