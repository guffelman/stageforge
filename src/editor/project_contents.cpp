#include "editor/project_contents.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

#include "courage/mod/mod_effects.hpp"
#include "editor/plugin_items.hpp"
#include "editor/plugin_rigs.hpp"
#include "editor/plugin_sounds.hpp"

namespace stageforge {
namespace {

TrackedValue<nlohmann::json> trackedPart(std::string title, PartEditor& part) {
    return {.title = std::move(title),
            .revision = [&part] { return part.revision(); },
            .read = [&part]() -> const nlohmann::json& { return part.held(); },
            .write = [&part](const nlohmann::json& to) { part.edit(to); }};
}

}  // namespace

ProjectEdits readProjectEdits(const std::filesystem::path& root) {
    return readProjectEdits(root, root);
}

ProjectEdits readProjectEdits(const std::filesystem::path& root,
                              const std::filesystem::path& newer) {
    const auto holder = [&](const std::filesystem::path& file) {
        return std::filesystem::exists(newer / file) ? newer : root;
    };
    ProjectEdits out{.models = readModelEdits(holder(kModelEdits) / kModelEdits),
                     .sounds = readSoundEdits(holder(kSoundEdits) / kSoundEdits),
                     .talks = readTalkList(holder(talksPart().file())),
                     .parts = {}};
    for (const auto part :
         {menuPart, itemsPart, missionsPart, cutscenesPart, effectsPart, pluginsPart}) {
        out.parts[part().name] = readPart(part(), holder(part().file()));
    }
    return out;
}

ProjectContents::ProjectContents(Loader& loader, std::filesystem::path previews)
    : models_(loader, std::move(previews)),
      sounds_(loader),
      talks_(loader),
      cutscenes_(loader),
      plugins_([this](const std::filesystem::path& folder) {
          addPluginItems(folder, plugins_.extensions().root(), items_);
          addPluginSounds(folder, sounds_);
      }),
      shapes_(loader),
      parts_{{{"the menu", &menu_},
              {"an item", &items_},
              {"a mission", &missions_},
              {"a cutscene", &cutscenes_.part()},
              {"an effect", &effects_.part()},
              {"a plugin", &plugins_.part()}}} {}

void ProjectContents::setProject(const stagekit::Extensions& extensions, ProjectEdits edits) {
    const std::filesystem::path& root = extensions.root();
    models_.setProject(root, std::move(edits.models));
    sounds_.setProject(root, std::move(edits.sounds));
    talks_.setProject(root, std::move(edits.talks));
    plugins_.setProject(extensions);
    for (const TitledPart& part : parts_) {
        part.editor->setProject(root, std::move(edits.parts.at(part.editor->name())));
    }
    noteSaved();
}

void ProjectContents::setEdits(ProjectEdits edits) {
    models_.setEdits(std::move(edits.models));
    sounds_.setEdits(std::move(edits.sounds));
    talks_.setTalks(std::move(edits.talks));
    for (const TitledPart& part : parts_) {
        part.editor->edit(std::move(edits.parts.at(part.editor->name())));
    }
}

void ProjectContents::track(UndoLog& log) {
    log.track<ModelEdits>({.title = "a model",
                           .revision = [this] { return models_.revision(); },
                           .read = [this]() -> const ModelEdits& { return models_.edits(); },
                           .write = [this](const ModelEdits& to) { models_.setEdits(to); }});
    log.track<SoundEdits>({.title = "a sound",
                           .revision = [this] { return sounds_.revision(); },
                           .read = [this]() -> const SoundEdits& { return sounds_.edits(); },
                           .write = [this](const SoundEdits& to) { sounds_.setEdits(to); }});
    log.track<nlohmann::json>({.title = "a conversation",
                               .revision = [this] { return talks_.revision(); },
                               .read = [this]() -> const nlohmann::json& { return talks_.talks(); },
                               .write = [this](const nlohmann::json& to) { talks_.setTalks(to); }});
    for (const TitledPart& part : parts_) {
        log.track(trackedPart(part.title, *part.editor));
    }
}

void ProjectContents::save() {
    models_.save();
    sounds_.save();
    talks_.save();
    for (const TitledPart& part : parts_) {
        part.editor->save();
    }
    noteSaved();
}

void ProjectContents::watch(const std::filesystem::path& assets,
                            const std::vector<std::string>& gameStages) {
    models_.watch();
    sounds_.watch();
    cutscenes_.watch(gameStages);
    talks_.setGameStages(gameStages);
    talks_.setLines(cutscenes_.lines());
    shapes_.watch(items_.held(), assets);
    effects_.watch(assets);
    plugins_.watch();
}

void ProjectContents::addTo(stagekit::Mod& mod) const {
    mod.overrides = models_.files();
    mod.overrides.merge(talks_.files());
    sounds_.addTo(mod);
    plugins_.addShaders(mod.shaders);
    PluginParts parts = plugins_.parts();
    mod.systems.merge(parts.systems);
    mod.itemUses.merge(parts.itemUses);
    mod.libraries.merge(parts.libraries);
    for (const std::string& name : plugins_.namesOn()) {
        addPluginRigs(plugins_.extensions().folder(name), name, rigs_, mod);
    }
    mod.menu = menu_.file();
    mod.items = items_.file();
    mod.missions = missions_.file();
    mod.itemPictures = shapes_.looks().pictures;
    mod.overrides.insert(shapes_.looks().overrides.begin(), shapes_.looks().overrides.end());
}

void ProjectContents::addSceneParts(stagekit::Mod& mod) const {
    cutscenes_.addTo(mod);
    if (stagekit::usesEffects(mod)) {
        effects_.requireBuilt();
        stagekit::addEffects(mod, *effects_.effects());
    }
}

void ProjectContents::requireBuilt() const {
    models_.requireBuilt();
    sounds_.requireBuilt();
    talks_.requireBuilt();
    shapes_.requireBuilt();
    cutscenes_.requireBuilt();
}

void ProjectContents::makeAgain() {
    sounds_.makeAgain();
    talks_.makeAgain();
    cutscenes_.makeAgain();
}

bool ProjectContents::ready() const {
    return models_.ready() && sounds_.ready() && talks_.ready() && shapes_.ready() &&
           cutscenes_.ready();
}

bool ProjectContents::unsaved() const {
    return models_.unsaved() || sounds_.unsaved() || talks_.unsaved() ||
           std::ranges::any_of(parts_, &PartEditor::unsaved, &TitledPart::editor);
}

unsigned ProjectContents::revision() const {
    unsigned out = models_.revision() + sounds_.revision() + talks_.revision();
    for (const TitledPart& part : parts_) {
        out += part.editor->revision();
    }
    return out;
}

std::vector<Writer> ProjectContents::unsavedWriters() const {
    std::vector<Writer> out;
    eachEditor([&](const std::string&, const auto& editor) {
        if (editor.unsaved()) {
            out.push_back(editor.writer());
        }
    });
    return out;
}

FileStates ProjectContents::unsavedFiles() const {
    FileStates out;
    eachEditor([&](const std::string& file, const auto& editor) {
        if (editor.unsaved()) {
            out[file] = saved_.at(file);
        }
    });
    return out;
}

void ProjectContents::noteSaved() {
    eachEditor([this](const std::string& file, const auto&) {
        saved_[file] = stateOf(models_.root() / file);
    });
}

}  // namespace stageforge
