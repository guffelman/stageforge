#include "editor/item_shapes.hpp"

#include <utility>

#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {

using nlohmann::json;

void ItemShapes::watch(const json& items, const std::filesystem::path& assets) {
    json own = json::array();
    Files files;
    for (const json& item : items) {
        json look{{"number", item.at("number")}};
        for (const char* part : {"model", "picture"}) {
            look[part] = item.at(part);
            if (look[part].is_string() && look[part] != "") {
                const auto file = assets / look[part].get<std::string>();
                files[file] = stagekit::fileTime(file);
            }
        }
        if (look["model"].is_string() || look["picture"].is_string()) {
            own.push_back(std::move(look));
        }
    }
    if (own == own_ && files == files_) {
        return;
    }
    own_ = std::move(own);
    files_ = std::move(files);
    ++request_;
    loader_.makeLooks(own_.dump(), assets, request_);
}

void ItemShapes::show(LooksMade& made) {
    if (made.request == request_) {
        looks_ = std::move(made.looks);
        problem_ = std::move(made.problem);
        made_ = request_;
        ++revision_;
    }
}

void ItemShapes::requireBuilt() const {
    if (!problem_.empty()) {
        stagekit::fail("{}", problem_);
    }
    if (!ready()) {
        stagekit::fail("the looks of the items are still being made");
    }
}

}  // namespace stageforge
