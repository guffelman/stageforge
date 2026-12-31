#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "assets/room_mesh.hpp"
#include "scene/camera.hpp"
#include "scene/instance.hpp"

namespace stageforge {

struct LaterDraw {
    std::size_t draw = 0;
    std::uint32_t batch = 0;
    std::uint32_t instance = 0;
    bool operator==(const LaterDraw&) const = default;
};

class GameOrder {
public:
    static constexpr std::size_t kActorSteps = 256;

    explicit GameOrder(const CameraView& camera) : camera_(camera) {}

    void addRoom(std::size_t draw, const std::vector<Batch>& batches, std::uint64_t visibleShapes,
                 std::uint32_t copies);
    void addActor(std::size_t draw, const std::vector<Batch>& batches, std::uint64_t visibleShapes,
                  std::span<const stagekit::Vec3> joints, std::span<const Instance> instances);
    [[nodiscard]] std::vector<LaterDraw> finish();
    [[nodiscard]] static std::size_t stepOf(float away);

private:
    enum class List : std::uint8_t { Room, LateRoom, Actor };
    struct Entry {
        List list = List::Room;
        std::size_t step = 0;
        std::size_t turn = 0;
        LaterDraw what;
    };

    const CameraView& camera_;
    std::size_t turns_ = 0;
    std::vector<Entry> entries_;
};

}  // namespace stageforge
