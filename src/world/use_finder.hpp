#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "world/errands.hpp"
#include "world/usage_index.hpp"

namespace stageforge {

struct FoundUse {
    RegionId region = 0;
    std::string id;
    stagekit::Vec3 position;
    float distance = 0;
};

class UseFinder {
public:
    static constexpr std::size_t kMostShown = 500;

    UseFinder(IErrands& errands, UsageIndex& index) : errands_(errands), index_(index) {}

    void open(std::shared_ptr<const OpenPlace> place);
    void close();
    void look(const std::string& model, const stagekit::Vec3& from);
    void stop();
    void update();

    [[nodiscard]] const std::string& model() const { return model_; }
    [[nodiscard]] std::size_t count() const;
    [[nodiscard]] const std::vector<FoundUse>& nearest() const { return nearest_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void read(const ModelUses& uses);

    IErrands& errands_;
    UsageIndex& index_;
    std::shared_ptr<const OpenPlace> place_;
    std::string model_;
    stagekit::Vec3 from_;
    std::vector<FoundUse> nearest_;
    std::size_t regions_ = 0;
    bool running_ = false;
    unsigned revision_ = 0;
};

}  // namespace stageforge
