#pragma once

#include <cstdint>
#include <string_view>

namespace stageforge {

class Hash {
public:
    Hash& add(std::string_view text) {
        for (const char letter : text) {
            add(std::uint64_t{static_cast<std::uint8_t>(letter)});
        }
        return *this;
    }

    Hash& add(std::uint64_t number) {
        value_ = (value_ ^ number) * kStep;
        return *this;
    }

    [[nodiscard]] std::uint64_t value() const { return value_; }
    [[nodiscard]] std::uint32_t half() const {
        return static_cast<std::uint32_t>(value_ ^ (value_ >> 32U));
    }

private:
    static constexpr std::uint64_t kStep = 0x100000001b3;
    std::uint64_t value_ = 0xcbf29ce484222325;
};

}  // namespace stageforge
