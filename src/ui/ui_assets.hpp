#pragma once

#include <creact/assets.hpp>

#include <filesystem>
#include <map>
#include <string>

namespace stageforge {

inline constexpr const char* kPiecePictures = "pieces";
inline constexpr const char* kAssetPictures = "pictures";
inline constexpr const char* kWorldPictures = "worlds";
inline constexpr const char* kTestPhotos = "test_photos";

class UiAssets final : public creact::IAssetSource {
public:
    using Folders = std::map<std::string, std::filesystem::path>;

    UiAssets(std::filesystem::path interface, Folders pictures);

    bool read(const std::string& name, std::vector<uint8_t>& out) const override;
    [[nodiscard]] bool exists(const std::string& name) const override;

private:
    [[nodiscard]] std::filesystem::path pathOf(const std::string& name) const;

    std::filesystem::path interface_;
    Folders pictures_;
};

}  // namespace stageforge
