#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "scene/camera.hpp"
#include "world/errands.hpp"
#include "world/world_catalogue.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

class Outline {
public:
    struct Item {
        std::string whole;
        std::vector<StockRef> pieces;
        float distance = 0;
    };
    struct Group {
        std::string kind;
        std::vector<Item> items;
        std::size_t pieces = 0;
    };
    struct Found {
        std::vector<Group> groups;
        std::vector<std::shared_ptr<const RegionBlock>> blocks;
        std::size_t objects = 0;
    };
    enum class Type : std::uint8_t { Changes, Change, Group, Item, Piece };
    struct Line {
        Type type = Type::Group;
        std::uint32_t group = 0;
        std::uint32_t item = 0;
        std::uint32_t piece = 0;
    };

    Outline(IErrands& errands, WorldStream& world, const WorldCatalogue& catalogue)
        : errands_(errands), world_(world), catalogue_(catalogue) {}

    void close();
    void watch(const CameraView& camera);
    void search(const std::string& words, std::size_t changes);
    void turn(const std::string& key);
    void reveal(const StockRef& ref, bool asWhole);

    [[nodiscard]] const std::vector<Line>& lines() const { return lines_; }
    [[nodiscard]] const Found& found() const { return *found_; }
    [[nodiscard]] const Item& item(const Line& line) const {
        return found_->groups[line.group].items[line.item];
    }
    [[nodiscard]] const stagekit::PlacedObject& object(const StockRef& piece) const;
    [[nodiscard]] bool isOpen(const std::string& key) const { return open_.contains(key); }
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] std::optional<std::size_t> revealed() const { return revealed_; }
    [[nodiscard]] std::string wholeTitle(const Item& item) const;

    [[nodiscard]] static std::string keyOf(const Group& group) { return "kind " + group.kind; }
    [[nodiscard]] static std::string keyOf(const Item& item);
    static constexpr std::string_view kChanges = "changes";

private:
    using Clock = std::chrono::steady_clock;
    struct Target {
        StockRef ref;
        bool asWhole = false;
    };

    void gather(const CameraView& camera);
    void lay();
    void openTarget();

    IErrands& errands_;
    WorldStream& world_;
    const WorldCatalogue& catalogue_;
    std::shared_ptr<const Found> found_ = std::make_shared<const Found>();
    std::set<std::string, std::less<>> open_{std::string(kChanges)};
    std::string words_;
    std::size_t changes_ = 0;
    std::vector<Line> lines_;
    std::optional<Target> target_;
    std::optional<std::size_t> revealed_;
    stagekit::Vec3 eye_;
    Mat4 projection_{};
    unsigned worldSeen_ = 0;
    bool fresh_ = false;
    bool running_ = false;
    Clock::time_point next_;
    unsigned revision_ = 0;
};

[[nodiscard]] std::string sharedTitle(std::span<const std::string_view> titles);

}  // namespace stageforge
