#include "ui/topics/world_json.hpp"

#include <cmath>

namespace stageforge {
namespace {

constexpr double kStep = 10;

}  // namespace

using nlohmann::json;

json rounded(const stagekit::Vec3& at) {
    const auto near = [](double value) { return std::round(value * kStep) / kStep; };
    return {near(at.x), near(at.y), near(at.z)};
}

json kindToJson(const WorldCatalogue& catalogue, std::string_view model) {
    const stagekit::ModelKind* kind = catalogue.kindOf(model);
    return kind != nullptr ? json{{"title", kind->title}, {"icon", kind->icon}} : json(nullptr);
}

json modelToJson(const Editor& editor, std::string_view model) {
    const WorldCatalogue& catalogue = editor.desk().catalogue();
    const AssetIndex* index = catalogue.index().get();
    const auto entry = index != nullptr ? index->find(model) : std::nullopt;
    if (!entry) {
        return nullptr;
    }
    const AssetIndex::Entry about = index->at(*entry);
    return {{"title", about.title},        {"kind", kindToJson(catalogue, model)},
            {"area", about.area},          {"tags", about.tags},
            {"size", rounded(about.size)}, {"readable", about.readable}};
}

}  // namespace stageforge
