#pragma once

#include <array>
#include <cstddef>
#include <filesystem>

namespace stageforge {

inline constexpr unsigned kFittingSpace = 0;
inline constexpr std::array<unsigned, 6> kMapSpaces{kFittingSpace, 2, 4, 8, 16, 32};

class MapSpace {
public:
    void open(std::filesystem::path file);
    void choose(unsigned gigabytes);

    [[nodiscard]] unsigned gigabytes() const { return gigabytes_; }
    [[nodiscard]] std::size_t bytes(std::size_t fitting) const;

private:
    std::filesystem::path file_;
    unsigned gigabytes_ = kFittingSpace;
};

}  // namespace stageforge
