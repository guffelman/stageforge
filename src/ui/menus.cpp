#include "ui/menus.hpp"

#include <format>

namespace stageforge {
namespace {

std::string message(std::string_view type) { return std::format(R"({{"type":"{}"}})", type); }

std::string showTab(std::string_view tab) {
    return std::format(R"({{"type":"show","tab":"{}"}})", tab);
}

Menu fileMenu(Editor& editor) {
    const auto isOpen = [&] { return editor.document().isOpen(); };
    Menu out{"File",
             {{"New Stage", message("create"), Shortcut{SDLK_N, true, false, true}},
              {"Open Stage...", showTab("stages"), Shortcut{SDLK_O, true, false, true}},
              {},
              {"Save", message("save"), Shortcut{SDLK_S, true, false, true}, isOpen},
              {"Show Mod Folder", message("showMod"), std::nullopt, isOpen}}};
#ifndef __APPLE__
    out.items.push_back({});
    out.items.push_back({"Exit", message("quit")});
#endif
    return out;
}

Menu editMenu(Editor& editor) {
    const auto isSelected = [&] { return editor.selection().object() != nullptr; };
    return {"Edit",
            {{"Undo", message("undo"), Shortcut{SDLK_Z, true},
              [&] { return editor.document().history().canUndo(); }},
             {"Redo", message("redo"), Shortcut{SDLK_Z, true, true},
              [&] { return editor.document().history().canRedo(); }},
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

std::string addShape(std::string_view shape) {
    return std::format(R"({{"type":"addShape","shape":"{}"}})", shape);
}

Menu addMenu(Editor& editor) {
    const auto isOpen = [&] { return editor.document().isOpen(); };
    const auto isCustom = [&] { return editor.document().isCustom(); };
    return {"Add",
            {{"Exit", message("addExit"), std::nullopt, isOpen},
             {"Arrival Point", message("addArrival"), std::nullopt, isOpen},
             {},
             {"Land", message("addLand"), std::nullopt, isCustom},
             {"Block", addShape("block"), std::nullopt, isCustom},
             {"Water", addShape("water"), std::nullopt, isCustom},
             {"Invisible Barrier", addShape("barrier"), std::nullopt, isCustom},
             {},
             {"Light and Sky", message("addLight"), std::nullopt, isCustom},
             {"Weather", message("addWeather"), std::nullopt, isOpen},
             {},
             {"Basics", showTab("basics"), std::nullopt, isOpen},
             {"Pieces of the Game", showTab("pieces"), std::nullopt, isOpen},
             {"Actors", showTab("actors"), std::nullopt, isOpen},
             {},
             {"Model from a File...", message("import"), Shortcut{SDLK_I, true}, isCustom}}};
}

MenuItem toolItem(Editor& editor, std::string title, Tool tool, SDL_Keycode key) {
    return {
        std::move(title),
        std::format(R"({{"type":"tool","tool":"{}"}})", kToolNames[static_cast<std::size_t>(tool)]),
        Shortcut{key}, nullptr,
        [&editor, tool] { return editor.mode() == Mode::Edit && editor.handles().tool() == tool; }};
}

Menu toolsMenu(Editor& editor) {
    const auto isShaping = [&] { return editor.mode() == Mode::Land; };
    return {"Tools",
            {toolItem(editor, "Move", Tool::Move, SDLK_1),
             toolItem(editor, "Turn", Tool::Turn, SDLK_2),
             toolItem(editor, "Scale", Tool::Scale, SDLK_3),
             {},
             {"Pick Pieces", R"({"type":"mode","mode":"pieces"})", Shortcut{SDLK_P},
              [&] { return editor.canPick(); }, [&] { return editor.mode() == Mode::Pieces; }},
             {"Shape the Land", R"({"type":"mode","mode":"land"})", Shortcut{SDLK_L},
              [&] { return editor.document().isCustom(); },
              [&] { return editor.mode() == Mode::Land; }},
             {},
             {"Larger Brush", R"({"type":"resizeBrush","by":1.25})", Shortcut{SDLK_RIGHTBRACKET},
              isShaping},
             {"Smaller Brush", R"({"type":"resizeBrush","by":0.8})", Shortcut{SDLK_LEFTBRACKET},
              isShaping}}};
}

Menu viewMenu(Editor& editor) {
    return {"View",
            {{"Go to Selected", message("frame"), Shortcut{SDLK_F},
              [&] { return editor.selection().object() != nullptr; }},
             {},
             {"Show What Is Solid", message("solids"), Shortcut{SDLK_B}, nullptr,
              [&] { return editor.view().solids(); }}}};
}

Menu playMenu(Editor& editor, const Playtest& playtest) {
    const auto isOpen = [&] { return editor.document().isOpen(); };
    return {"Play",
            {{"Play from Here", message("playGame"), Shortcut{SDLK_F5, false, false, true}, isOpen},
             {"Stop", message("stopGame"), Shortcut{SDLK_F5, false, true, true},
              [&] { return playtest.game().state() != GameProcess::State::Stopped; }},
             {},
             {"Stage Script", message("stageScript"), std::nullopt, isOpen},
             {"Choose the Game...", message("chooseGame")}}};
}

}  // namespace

std::vector<Menu> makeMenus(Editor& editor, const Playtest& playtest) {
    return {fileMenu(editor),  editMenu(editor), addMenu(editor),
            toolsMenu(editor), viewMenu(editor), playMenu(editor, playtest)};
}

}  // namespace stageforge
