#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "assets/picture_order.hpp"

namespace stageforge {

using PictureId = std::uint32_t;
using ModelId = std::uint32_t;

inline constexpr int kMostPixels = 8192;

class PictureTable {
public:
    [[nodiscard]] PictureId hold(const std::string& key, bool isExact, ModelId user);
    void release(PictureId picture, ModelId user);
    [[nodiscard]] std::vector<ModelId> receive(const PictureRead& read);

    void beginNeeds(int mostPixels = kMostPixels) {
        ++now_;
        most_ = mostPixels;
    }
    void need(PictureId picture, float span, float pixel, float rank);
    [[nodiscard]] std::size_t demand() const;
    [[nodiscard]] std::size_t demandOfOne(PictureId picture) const;
    [[nodiscard]] std::vector<PictureOrder> plan(std::size_t room);

    [[nodiscard]] bool isShown(PictureId picture) const { return pictures_[picture].isShown; }
    [[nodiscard]] bool wantsPlan() const { return isStale_; }
    [[nodiscard]] bool isSqueezed() const { return isSqueezed_; }
    [[nodiscard]] std::size_t bytes() const { return bytes_; }
    [[nodiscard]] std::size_t waiting() const { return waiting_; }

private:
    struct Picture {
        std::string key;
        std::vector<ModelId> users;
        bool isExact = false;
        bool isShown = false;
        bool isWhole = false;
        int answered = 0;
        int held = 0;
        std::size_t bytes = 0;
        int largest = 0;
        std::size_t largestBytes = 0;
        int wanted = 0;
        int planned = 0;
        float rank = std::numeric_limits<float>::infinity();
        std::uint64_t needed = 0;
    };

    [[nodiscard]] static std::size_t sizeAt(const Picture& picture, int pixels);
    [[nodiscard]] std::size_t wantedBytes(const Picture& picture) const;
    [[nodiscard]] std::vector<PictureId> farthestFirst() const;
    void fit(const std::vector<PictureId>& farthestFirst, std::size_t room);

    std::vector<Picture> pictures_;
    std::vector<PictureId> free_;
    std::map<std::pair<std::string, bool>, PictureId> ids_;
    std::size_t bytes_ = 0;
    std::size_t waiting_ = 0;
    std::uint64_t now_ = 0;
    int most_ = kMostPixels;
    bool isStale_ = false;
    bool isSqueezed_ = false;
};

}  // namespace stageforge
