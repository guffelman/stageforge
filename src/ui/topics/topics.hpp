#pragma once

#include <filesystem>
#include <optional>

#include "editor/editor.hpp"
#include "editor/live_stage.hpp"
#include "editor/live_world.hpp"
#include "platform/sound_player.hpp"
#include "play/playtest.hpp"
#include "project/script_check.hpp"
#include "render/frame.hpp"
#include "render/frame_pace.hpp"
#include "scene/view_quality.hpp"
#include "ui/commands.hpp"
#include "ui/file_picker.hpp"
#include "ui/pages.hpp"
#include "ui/session.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

struct UiPorts {
    Commands& commands;
    UiFeed& feed;
    FilePicker& picker;
    Pages& pages;
};

void addProjects(const UiPorts& ui, Editor& editor, Playtest& playtest, Session& session);
void addRecovery(const UiPorts& ui, Session& session, const Recovery& recovery);
void addStages(const UiPorts& ui, Editor& editor, Session& session);
void addView(const UiPorts& ui, Editor& editor, FramePace& pace, ViewQuality& quality,
             std::optional<Area>& area);
void addObjects(const UiPorts& ui, Editor& editor);
void addWorld(const UiPorts& ui, Editor& editor);
void addAreas(const UiPorts& ui, Editor& editor);
void addMap(const UiPorts& ui, Editor& editor);
void addMarkers(const UiPorts& ui, Editor& editor);
void addViewMarkers(const UiPorts& ui, Editor& editor, const std::optional<Area>& area);
void addViewThings(const UiPorts& ui, Editor& editor, const std::optional<Area>& area);
void addLayers(const UiPorts& ui, Editor& editor);
void addWorldAssets(const UiPorts& ui, Editor& editor);
void addOutline(const UiPorts& ui, Editor& editor, const std::optional<Area>& area);
void addBuilding(const UiPorts& ui, Editor& editor);
void addPieces(const UiPorts& ui, Editor& editor);
void addAnimations(const UiPorts& ui, Editor& editor);
void addModels(const UiPorts& ui, Editor& editor);
void addPaint(const UiPorts& ui, Editor& editor);
void addSounds(const UiPorts& ui, Editor& editor, SoundPlayer& player);
void addTalks(const UiPorts& ui, Editor& editor);
void addCutscenes(const UiPorts& ui, Editor& editor, LiveStage& live);
void addMoves(const UiPorts& ui, Editor& editor);
void addProjectParts(const UiPorts& ui, Editor& editor);
void addPlugins(const UiPorts& ui, Editor& editor);
void addScripts(const UiPorts& ui, Editor& editor, const Playtest& playtest);
void addScriptCheck(const UiPorts& ui, ScriptCheck& check);
void addShaders(const UiPorts& ui, Editor& editor);
void addFiles(const UiPorts& ui, Editor& editor);
void addPacks(const UiPorts& ui, Editor& editor);
void addPrefabs(const UiPorts& ui, Editor& editor);
void addPlay(const UiPorts& ui, Editor& editor, Playtest& playtest, LiveStage& live,
             Session& session);
void addOtherMods(const UiPorts& ui, Editor& editor, Playtest& playtest, LiveStage& live);
void addSaves(const UiPorts& ui, SaveLibrary& saves);
void addOptions(const UiPorts& ui, Playtest& playtest);
void addFlowRun(const UiPorts& ui, Editor& editor, Playtest& playtest);
void addVersions(const UiPorts& ui, Editor& editor, Playtest& playtest, Session& session);
void addTests(const UiPorts& ui, Editor& editor, Playtest& playtest);
void addLive(const UiPorts& ui, Playtest& playtest, LiveStage& live, LiveWorld& world);

void sendArrivals(UiFeed& feed, const ArrivalList& list);
void dropFile(const UiPorts& ui, Editor& editor, const std::filesystem::path& file);

}  // namespace stageforge
