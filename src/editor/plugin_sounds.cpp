#include "editor/plugin_sounds.hpp"

#include "stagekit/utility/files.hpp"

namespace stageforge {

void addPluginSounds(const std::filesystem::path& plugin, SoundEditor& sounds) {
    for (const auto& [name, edit] : readSoundEdits(plugin / kSoundEdits)) {
        if (!sounds.edits().contains(name)) {
            sounds.adopt(name, edit, stagekit::safePath(plugin, edit.source));
        }
    }
}

}  // namespace stageforge
