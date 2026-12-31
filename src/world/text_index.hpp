#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace stageforge {

class TextIndex {
public:
    void add(std::string_view text);
    void finish();

    [[nodiscard]] std::vector<std::uint32_t> find(std::string_view words) const;
    [[nodiscard]] std::size_t size() const { return starts_.size() - 1; }
    [[nodiscard]] std::size_t bytes() const;

private:
    [[nodiscard]] std::string_view at(std::uint32_t entry) const {
        return std::string_view(text_).substr(starts_[entry], starts_[entry + 1] - starts_[entry]);
    }
    [[nodiscard]] std::span<const std::uint32_t> listOf(std::uint32_t key) const {
        return std::span(entries_).subspan(firsts_[key], firsts_[key + 1] - firsts_[key]);
    }
    [[nodiscard]] std::vector<std::uint32_t> candidates(
        const std::vector<std::string>& words) const;

    std::string text_;
    std::vector<std::uint32_t> starts_{0};
    std::vector<std::uint32_t> firsts_;
    std::vector<std::uint32_t> entries_;
};

[[nodiscard]] std::vector<std::uint32_t> common(std::span<const std::uint32_t> a,
                                                std::span<const std::uint32_t> b);

}  // namespace stageforge
