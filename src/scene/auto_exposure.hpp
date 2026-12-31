#pragma once

#include <optional>
#include <vector>

#include "stagekit/plugin/weather.hpp"

namespace stageforge {

[[nodiscard]] float measuredStops(std::vector<float> stops, const stagekit::Exposure& eye);
[[nodiscard]] float exposureFor(float measured, const stagekit::Exposure& eye);

class AutoExposure {
public:
    void begin(float seconds);
    void see(std::vector<float> stops, const stagekit::Exposure& eye);
    void adapt(const stagekit::Exposure& eye);
    void forget() { *this = {}; }
    [[nodiscard]] std::optional<float> exposure() const;
    [[nodiscard]] bool isSettled() const;

private:
    float seconds_ = 0;
    float passed_ = 0;
    std::optional<float> target_;
    std::optional<float> current_;
    int same_ = 0;
};

}  // namespace stageforge
