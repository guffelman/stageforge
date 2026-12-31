#include "ui/menus.hpp"

#include <format>
#include <string_view>

namespace stageforge {
namespace {

using nlohmann::json;

#ifdef __APPLE__
constexpr const char* kShowProject = "Show Project in Finder";
#else
constexpr const char* kShowProject = "Show Project Folder";
#endif

json message(std::string_view type) { return {{"type", type}}; }

json showTab(std::string_view tab) { return {{"type", "show"}, {"tab", tab}}; }

std::string placeTitle(const Playtest& playtest, const Session& session) {
    if (session.asking()) {
        return "Place";
    }
    std::string out = playtest.chosenGame().placeWord().one;
    if (!out.empty() && out.front() >= 'a' && out.front() <= 'z') {
        out.front() = static_cast<char>(out.front() - 'a' + 'A');
    }
    return out;
}

Menu fileMenu(Editor& editor, const Playtest& playtest, const Session& session) {
    const std::string place = placeTitle(playtest, session);
    Menu out{"File",
             {{"New " + place, message("create"), Shortcut{SDLK_N, true, false, true},
               [&] { return !session.asking() && playtest.chosenGame().worlds() == nullptr; }},
              {"Open " + place + "...", message("showStages"), Shortcut{SDLK_O, true, false, true},
               [&] { return !session.asking(); }},
              {},
              {"Save", message("save"), Shortcut{SDLK_S, true, false, true}, [&] {
                   const Document& document = editor.document();
                   return document.isOpen() || document.unsaved() || document.needsBuild();
               }}}};
#ifndef __APPLE__
    out.items.push_back({});
    out.items.push_back({"Exit", message("quit")});
#endif
    return out;
}

Menu projectMenu(Editor& editor, const Playtest& playtest, const Session& session) {
    const auto isSaved = [&] { return editor.document().project().isSaved(); };
    const auto isInMod = [&] { return editor.document().project().has(editor.scene().stage()); };
    return {"Project",
            {{"Choose a Game...", message("chooseModule")},
             {"Choose Game Disc...", message("chooseDisc"), std::nullopt,
              [&] { return session.asking() || playtest.usesDisc(); }},
             {"New Project...", message("newProject"), Shortcut{SDLK_N, true, true, true}},
             {"Open Project...", message("chooseProject"), Shortcut{SDLK_O, true, true, true}},
             {"Open Project Folder...", message("chooseProjectFolder")},
             {"Open Recent...", message("recentProjects")},
             {"Save Project As...", message("saveProjectAs"), Shortcut{SDLK_S, true, true, true}},
             {},
             {"Project Details...", showTab("settings/project")},
             {kShowProject, message("showProject"), std::nullopt, isSaved},
             {"Export Mod...", message("exportMod"), Shortcut{SDLK_E, true, true, true}},
             {"Show Mod Folder", message("showMod"), std::nullopt, isSaved},
             {"Leave This " + placeTitle(playtest, session) + " Out of the Mod",
              message("leaveOut"), std::nullopt, isInMod}}};
}

Menu editMenu(Editor& editor) {
    const auto isSelected = [&] { return editor.selection().object() != nullptr; };
    return {"Edit",
            {{"Undo", message("undo"), Shortcut{SDLK_Z, true},
              [&] { return editor.document().canUndo(); }},
             {"Redo", message("redo"), Shortcut{SDLK_Z, true, true},
              [&] { return editor.document().canRedo(); }},
             {},
             {"Copy", message("copy"), Shortcut{SDLK_C, true}, isSelected},
             {"Paste", message("paste"), Shortcut{SDLK_V, true},
              [&] { return editor.tools().canPaste(); }},
             {"Duplicate", message("duplicate"), Shortcut{SDLK_D, true}, isSelected},
             {"Delete", message("remove"), Shortcut{SDLK_DELETE}, isSelected},
             {},
             {"Select All", message("selectAll"), Shortcut{SDLK_A, true},
              [&] { return editor.document().isOpen(); }},
             {"Select Nothing", message("deselect"), Shortcut{SDLK_ESCAPE}},
             {},
             {"Drop to the Ground", message("ground"), Shortcut{SDLK_G}, isSelected},
             {"Snap to Steps", message("snap"), std::nullopt, nullptr,
              [&] { return editor.handles().snapping(); }}}};
}

json addShape(std::string_view shape) { return {{"type", "addShape"}, {"shape", shape}}; }

json setMode(Mode mode) { return {{"type", "mode"}, {"mode", nameOf(mode)}}; }

json resizeBrush(double by) { return {{"type", "resizeBrush"}, {"by", by}}; }

Menu addMenu(Editor& editor) {
    const auto isOpen = [&] { return editor.document().isOpen(); };
    const auto isCustom = [&] { return editor.document().isCustom(); };
    const auto hasRooms = [isOpen, &editor] {
        return isOpen() && !editor.view().rooms().shown().empty();
    };
    return {"Add",
            {{"Exit", message("addExit"), std::nullopt, isOpen},
             {"Arrival Point", message("addArrival"), std::nullopt, isOpen},
             {},
             {"Land", message("addLand"), std::nullopt, isOpen},
             {"Room", addShape("room"), std::nullopt, hasRooms},
             {"Doorway", addShape("doorway"), std::nullopt, isOpen},
             {"Block", addShape("block"), std::nullopt, isOpen},
             {"Water", addShape("water"), std::nullopt, isOpen},
             {"Invisible Barrier", addShape("barrier"), std::nullopt, isOpen},
             {},
             {"Light and Sky", message("addLight"), std::nullopt, isCustom},
             {"Lamp", message("addLamp"), std::nullopt, isCustom},
             {"Weather", message("addWeather"), std::nullopt, isOpen},
             {},
             {"Basics", showTab("game/basics"), std::nullopt, isOpen},
             {"Pieces of the Game", showTab("game/pieces"), std::nullopt, isOpen},
             {"Actors", showTab("game/actors"), std::nullopt, isOpen},
             {},
             {"New Model in Blender", message("newModel"), std::nullopt, isOpen},
             {"Model from a File...", message("import"), Shortcut{SDLK_I, true}, isOpen}}};
}

MenuItem toolItem(Editor& editor, std::string title, Tool tool, SDL_Keycode key) {
    return {
        std::move(title), json{{"type", "tool"}, {"tool", nameOf(tool)}}, Shortcut{key}, nullptr,
        [&editor, tool] { return editor.mode() == Mode::Edit && editor.handles().tool() == tool; }};
}

Menu toolsMenu(Editor& editor) {
    const auto hasBrush = [&] {
        return editor.mode() == Mode::Land || editor.mode() == Mode::Paint;
    };
    return {
        "Tools",
        {toolItem(editor, "Move", Tool::Move, SDLK_1),
         toolItem(editor, "Turn", Tool::Turn, SDLK_2),
         toolItem(editor, "Scale", Tool::Scale, SDLK_3),
         {},
         {"Pick Pieces", setMode(Mode::Pieces), Shortcut{SDLK_P}, [&] { return editor.canPick(); },
          [&] { return editor.mode() == Mode::Pieces; }},
         {"Shape the Land", setMode(Mode::Land), Shortcut{SDLK_L},
          [&] { return editor.document().isOpen(); }, [&] { return editor.mode() == Mode::Land; }},
         {"Paint a Barrier", setMode(Mode::Barrier), Shortcut{SDLK_K},
          [&] { return editor.document().isOpen(); },
          [&] { return editor.mode() == Mode::Barrier; }},
         {},
         {"Larger Brush", resizeBrush(1.25), Shortcut{SDLK_RIGHTBRACKET}, hasBrush},
         {"Smaller Brush", resizeBrush(0.8), Shortcut{SDLK_LEFTBRACKET}, hasBrush}}};
}

Menu viewMenu(Editor& editor, const Playtest& playtest, const Session& session,
              const FramePace& pace) {
    Menu out{"View",
             {{"Find Anything", showTab("search"), Shortcut{SDLK_K, true}},
              {},
              {"Go to Selected", message("frame"), Shortcut{SDLK_F},
               [&] { return editor.selection().object() != nullptr; }},
              {},
              {"Show What Is Solid", message("solids"), Shortcut{SDLK_B}, nullptr,
               [&] { return editor.view().solids(); }},
              {"Show Paths", message("paths"), std::nullopt, nullptr,
               [&] { return editor.view().paths(); }},
              {"Show Light Points", message("probes"), std::nullopt, nullptr,
               [&] { return editor.view().showsProbes(); }},
              {}}};
    for (const unsigned rate : kFrameRates) {
        out.items.push_back({rate == kDisplayRate ? "Draw as Fast as the Display"
                                                  : std::format("Draw at {} FPS", rate),
                             json{{"type", "frameRate"}, {"rate", rate}}, std::nullopt,
                             [&pace, rate] { return pace.reaches(rate); },
                             [&pace, rate] { return pace.rate() == rate; }});
    }
    if (session.asking() || playtest.chosenGame().worlds() == nullptr) {
        return out;
    }
    out.items.push_back({});
    for (const unsigned space : kMapSpaces) {
        out.items.push_back(
            {space == kFittingSpace ? "World Map: Space to Fit the Disk"
                                    : std::format("World Map: up to {} GB", space),
             json{{"type", "mapSpace"}, {"gigabytes", space}}, std::nullopt, nullptr,
             [&editor, space] { return editor.desk().space().gigabytes() == space; }});
    }
    return out;
}

Menu playMenu(Editor& editor, const Playtest& playtest, const Session& session) {
    const auto isOpen = [&] { return editor.document().isOpen(); };
    const auto canPlay = [&] { return playtest.chosenGame().launcher() != nullptr; };
    const auto hasSaves = [&] { return playtest.chosenGame().saves() != nullptr; };
    const std::string choose =
        session.asking() ? "Choose Game..." : "Choose " + playtest.chosenGame().title() + "...";
    Menu out{"Play",
             {{"Play from Here", message("playGame"), Shortcut{SDLK_F5, false, false, true},
               [=] { return isOpen() && canPlay(); }},
              {"Stop", message("stopGame"), Shortcut{SDLK_F5, false, true, true},
               [&] { return playtest.game().state() != GameProcess::State::Stopped; }},
              {placeTitle(playtest, session) + " Script", message("stageScript"), std::nullopt,
               [&] {
                   return editor.document().isOpen() &&
                          playtest.chosenGame().scripting() != nullptr;
               }},
              {},
              {"Start a New Game", message("useSave"), std::nullopt, hasSaves,
               [&] { return !playtest.saves().chosen(); }},
              {"Start from a Save...", message("showSaves"), std::nullopt, hasSaves,
               [&] { return playtest.saves().chosen().has_value(); }},
              {"Open a Save File...", message("chooseSave"), std::nullopt, hasSaves},
              {"Add a Save Folder...", message("addSaves"), std::nullopt, hasSaves},
              {},
              {choose, message("chooseGame"), std::nullopt, canPlay},
              {"Connect to an Open Game", message("connectGame"), std::nullopt, canPlay}}};
    if (playtest.games().size() > 1) {
        out.items.push_back({});
        for (const auto& game : playtest.games()) {
            out.items.push_back({game->title(), json{{"type", "framework"}, {"id", game->id()}},
                                 std::nullopt, nullptr, [&playtest, id = game->id()] {
                                     return playtest.chosenGame().id() == id;
                                 }});
        }
    }
    return out;
}

Menu helpMenu() {
    return {"Help",
            {{"Guide", showTab("guide"), Shortcut{SDLK_F1, false, false, true}},
             {"Keys", showTab("guide/Keys")}}};
}

json toJson(const MenuItem& item) {
    return {{"title", item.title},
            {"command", item.command},
            {"keys", item.shortcut ? item.shortcut->text() : ""},
            {"enabled", item.isEnabled()},
            {"checked", item.isChecked()}};
}

}  // namespace

std::vector<Menu> makeMenus(Editor& editor, const Playtest& playtest, const Session& session,
                            const FramePace& pace) {
    return {fileMenu(editor, playtest, session),
            projectMenu(editor, playtest, session),
            editMenu(editor),
            addMenu(editor),
            toolsMenu(editor),
            viewMenu(editor, playtest, session, pace),
            playMenu(editor, playtest, session),
            helpMenu()};
}

json menusMessage(const std::vector<Menu>& menus) {
    json out = json::array();
    for (const Menu& menu : menus) {
        json items = json::array();
        std::ranges::transform(menu.items, std::back_inserter(items), toJson);
        out.push_back({{"title", menu.title}, {"items", std::move(items)}});
    }
    return {{"type", "menus"}, {"menus", std::move(out)}};
}

json shortcutsMessage(const std::vector<Menu>& menus) {
    json out = json::array();
    for (const Menu& menu : menus) {
        for (const MenuItem& item : menu.items) {
            if (item.shortcut) {
                out.push_back({{"title", item.title}, {"keys", item.shortcut->text()}});
            }
        }
    }
    return {{"type", "shortcuts"}, {"shortcuts", std::move(out)}};
}

}  // namespace stageforge
