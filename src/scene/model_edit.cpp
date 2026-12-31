#include "scene/model_edit.hpp"

#include <nlohmann/json.hpp>

#include "scene/material_json.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr int kVersion = 2;

json toJson(const GameFile& file, const ModelEdit& edit) {
    json materials = json::object();
    for (const auto& [name, material] : edit.materials) {
        materials[name] = materialToJson(material);
    }
    json out{{"archive", file.archive},
             {"file", file.file},
             {"source", edit.source},
             {"pictures", edit.pictures},
             {"materials", std::move(materials)}};
    if (edit.paint != nullptr) {
        out["paint"] = paintToJson(*edit.paint);
    }
    return out;
}

ModelEdit fromJson(const json& in) {
    ModelEdit out;
    if (const auto source = in.at("source").get<std::string>(); !source.empty()) {
        out.source = stagekit::projectPath(source);
    }
    for (const auto& [name, file] : in.at("pictures").items()) {
        out.pictures[name] = stagekit::projectPath(file.get<std::string>());
    }
    for (const auto& [name, material] : in.at("materials").items()) {
        readMaterial(material, out.materials[name]);
    }
    if (const auto paint = in.find("paint"); paint != in.end()) {
        out.paint = std::make_shared<const ModelPaint>(readPaint(*paint));
    }
    return out;
}

}  // namespace

ModelEdits readModelEdits(const std::filesystem::path& file) {
    ModelEdits out;
    if (!std::filesystem::exists(file)) {
        return out;
    }
    try {
        const json in = stagekit::parseJson(stagekit::readText(file));
        if (in.at("version").get<int>() > kVersion) {
            stagekit::fail("{} was saved by a newer stageforge, update to open it", file.string());
        }
        for (const json& model : in.at("models")) {
            out[{model.at("archive").get<std::string>(), model.at("file").get<std::string>()}] =
                fromJson(model);
        }
    } catch (const json::exception& error) {
        stagekit::fail("{} is damaged and was left as it is: {}", file.string(), error.what());
    }
    return out;
}

void writeModelEdits(const std::filesystem::path& file, const ModelEdits& edits) {
    json models = json::array();
    for (const auto& [model, edit] : edits) {
        models.push_back(toJson(model, edit));
    }
    stagekit::replaceText(
        file, json{{"version", kVersion}, {"models", std::move(models)}}.dump(2) + "\n");
}

}  // namespace stageforge
