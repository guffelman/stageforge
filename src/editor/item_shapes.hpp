#pragma once

#include <filesystem>
#include <map>
#include <nlohmann/json.hpp>
#include <string>

#include "assets/loader.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/file_time.hpp"

namespace stageforge {

class ItemShapes {
public:
    explicit ItemShapes(Loader& loader) : loader_(loader) {}

    void watch(const nlohmann::json& items, const std::filesystem::path& assets);
    void show(LooksMade& made);

    [[nodiscard]] bool ready() const { return made_ == request_; }
    void requireBuilt() const;
    [[nodiscard]] const stagekit::ItemLooks& looks() const { return looks_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    using Files = std::map<std::filesystem::path, stagekit::FileTime>;

    Loader& loader_;
    nlohmann::json own_ = nlohmann::json::array();
    Files files_;
    stagekit::ItemLooks looks_;
    std::string problem_;
    unsigned request_ = 0;
    unsigned made_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
