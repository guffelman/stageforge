#pragma once

#include <creact/assets.hpp>

#include <filesystem>

namespace stageforge {

inline constexpr std::string_view kPictureFolder = "pieces/";

class UiAssets final : public creact::IAssetSource {
public:
    UiAssets(std::filesystem::path interface, std::filesystem::path pictures);

    bool read(const std::string& name, std::vector<uint8_t>& out) const override;
    [[nodiscard]] bool exists(const std::string& name) const override;

private:
    [[nodiscard]] std::filesystem::path pathOf(const std::string& name) const;

    std::filesystem::path interface_;
    std::filesystem::path pictures_;
};

}  // namespace stageforge
