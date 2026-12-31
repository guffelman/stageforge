#include "ui/topics/topics.hpp"

#include <format>
#include <utility>

#include "project/shaders.hpp"
#include "scene/material_json.hpp"
#include "ui/open_file.hpp"
#include "ui/topics/object_json.hpp"
#include "ui/ui_assets.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

const FileChoice kAsset{"asset", FileChoice::Dialog::OpenOne, "Models",
                        typesOf({AssetKind::Model}) + ";bmd"};
const FileChoice kPicture{"picture", FileChoice::Dialog::OpenOne, "Pictures",
                          typesOf({AssetKind::Picture})};

json modelMessage(const ModelEditor& models) {
    json out{{"type", "model"}, {"model", nullptr}, {"changed", json::array()}};
    for (const auto& [file, edit] : models.edits()) {
        out["changed"].push_back(file.path());
    }
    const ModelDetails* details = models.details();
    if (details == nullptr) {
        return out;
    }
    const ModelEdit& edit = models.current();
    json pictures = json::array();
    for (const PictureInfo& picture : details->pictures) {
        const auto changed = edit.pictures.find(picture.name);
        pictures.push_back(
            {{"name", picture.name},
             {"width", picture.width},
             {"height", picture.height},
             {"preview", picture.preview.empty()
                             ? json(nullptr)
                             : json(std::format("{}/{}", kAssetPictures, picture.preview))},
             {"source", changed != edit.pictures.end() ? json(changed->second) : json(nullptr)}});
    }
    json materials = json::array();
    for (const MaterialInfo& material : details->materials) {
        json item = lookToJson(material.look);
        item["name"] = material.name;
        item["effect"] = shaderOf(material.name);
        item["pictures"] = material.pictures;
        item["changed"] = edit.materials.contains(material.name);
        materials.push_back(std::move(item));
    }
    out["model"] = {{"archive", details->file.archive},
                    {"file", details->file.file},
                    {"triangles", details->triangles},
                    {"joints", details->joints},
                    {"source", edit.source},
                    {"painted", edit.paint != nullptr},
                    {"pictures", std::move(pictures)},
                    {"materials", std::move(materials)}};
    return out;
}

std::string nameIn(const json& in) { return in.at("name").get<std::string>(); }

void openMade(const UiPorts& ui, const std::optional<fs::path>& file,
              void (*open)(const fs::path&)) {
    if (file) {
        open(*file);
    } else {
        ui.feed.say("Making the file...");
    }
}

}  // namespace

void addModels(const UiPorts& ui, Editor& editor) {
    ModelEditor& models = editor.document().models();
    ui.commands.add("openModel", [&](const json& in) {
        editor.openModel({in.at("archive").get<std::string>(), in.at("file").get<std::string>()});
    });
    ui.commands.add("closeModel", [&](const json&) { editor.closeModel(); });
    ui.commands.add("editModel", [&](const json&) {
        const bool picture = models.details() != nullptr && isPicture(models.details()->file);
        openMade(ui, models.edit(), picture ? openPicture : openBlender);
    });
    ui.commands.add("loadModel", [&](const json&) {
        ui.picker.pick(kAsset, [&](const fs::path& file) { models.load(file); });
    });
    ui.commands.add("restoreModel", [&](const json&) { models.restore(); });
    ui.commands.add("editPicture", [&](const json& in) {
        openMade(ui, models.editPicture(nameIn(in)), openPicture);
    });
    ui.commands.add("loadPicture", [&](const json& in) {
        ui.picker.pick(kPicture, [&, name = nameIn(in)](const fs::path& file) {
            models.loadPicture(name, file);
        });
    });
    ui.commands.add("restorePicture", [&](const json& in) { models.restorePicture(nameIn(in)); });
    ui.commands.add("material", [&](const json& in) {
        const auto& materials = models.current().materials;
        const auto found = materials.find(nameIn(in));
        MaterialEdit edit = found != materials.end() ? found->second : MaterialEdit();
        readMaterial(in, edit);
        models.setMaterial(nameIn(in), edit);
    });
    ui.commands.add("restoreMaterial", [&](const json& in) { models.restoreMaterial(nameIn(in)); });
    ui.feed.watch([&] { return models.revision(); }, [&] { return modelMessage(models); });
    ui.feed.watch([&] { return editor.catalogue().revision(); },
                  [&] {
                      return json{{"type", "models"},
                                  {"files", listFiles(editor.catalogue().models())}};
                  });
}

}  // namespace stageforge
