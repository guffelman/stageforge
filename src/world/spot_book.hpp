#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "stagekit/plugin/worlds.hpp"
#include "world/text_index.hpp"

namespace stageforge {

class SpotBook {
public:
    void open(const std::vector<stagekit::WorldSpot>& spots);
    void close();

    [[nodiscard]] std::vector<std::uint32_t> search(std::string_view words,
                                                    std::string_view group) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] const std::vector<std::string_view>& groups() const { return groups_; }

private:
    const std::vector<stagekit::WorldSpot>* spots_ = nullptr;
    std::vector<std::string_view> groups_;
    TextIndex index_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
