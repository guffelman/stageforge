<p align="center">
  <img src="assets/banner.png" alt="stageforge">
</p>

stageforge is a mod editor for games. Open one of a game's stages or start your own, change it, and press Play. The game
stays connected to the editor, so most changes show up while you're playing.

The first game it supports is [Courage Rebirthed](https://github.com/Linifadomra/Courage-Rebirthed).

![The editor connected to a running game](assets/editor.jpg)

## What you can do

- Edit the game's stages, or build new ones from rooms, doors, land and ready-made pieces
- Bring in `.blend`, `.glb` and `.gltf` models, and see each save in Blender show up in the editor
- Make your own NPCs, enemies and bosses
- Write dialog, cutscenes and side missions
- Add items, and a menu for your mod
- Change the light, sky, effects, shaders, textures, music and sounds
- Script anything else in Luau, as code or as a flow of cards, with a console, a profiler and tests that run in the game
- Turn on movement, combat, hair, weather and lighting that come built in
- Add plugins from a folder or a Git repo

## Status

Still early, and I work on it on macOS. It has Windows and Linux code too, but that's had a lot less testing. On
Windows, Play runs its own copy of the game, so your real saves, mods and settings stay as they are.

The goal is an editor for any game, with games and file formats added as plugins. Courage Rebirthed is a plugin that
comes with it and has every tool. The plugin of another game can bring the places of its map: you fly through them, add
objects, change or remove what is there, and save it as a file for that game. You can set the hour and the weather to see
it with sun, shadows, lamps, fog and rain. The asset browser and the other tools are still for Courage Rebirthed.

## Building

You need CMake 3.25, a C++20 compiler and [Bun](https://bun.sh). Everything else is downloaded, including
[stagekit](https://github.com/guffelman/stagekit), which does the reading, writing and building of mods.

```sh
cmake -S . -B build
cmake --build build --parallel
build/stageforge "Twilight Princess.iso"
```

You bring your own copy of the game. `.iso`, `.rvz`, `.gcz`, `.ciso`, `.wbfs` and `.wia` all work. To use Play, pick your
copy of Courage Rebirthed from the menu once. Blender is optional, but you need it for `.blend` files.

If you're working on stagekit at the same time, point the build at your copy:

```sh
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_STAGEKIT=/path/to/stagekit
```

## Getting started

1. Click the stage name at the top to open one of the game's stages, or start a new one.
2. Hold the right mouse button and use WASD to fly around.
3. Drag things in from Assets.
4. Press **Play**.
5. When you're done, **Export Mod** in the Project menu makes one file you can share.

The icons on the left switch between workspaces for your mod, stages, story, items and code. Drag the tabs to rearrange
them, and save it as your own layout. The **Changes** tab shows what you changed in one of the game's stages and can put
it back.

The Guide (F1) covers everything else.

| Key | |
| --- | --- |
| `1` `2` `3` | move, turn, scale |
| `Cmd+K` / `Ctrl+K` | find anything |
| `F` | go to the selected object |
| `G` | drop it to the ground |
| `L` | shape land |
| `K` | paint a barrier |
| `B` | show what's solid |
| `F5` | play from here |

## Plugins

Plugins add to a mod. The plugin of another game can bring the places of its map too.

A plugin is a folder with a `plugin.json` and some scripts. A script named `system` runs in every stage, and the others
can be given to any actor.

```json
{
  "name": "whip",
  "title": "Whip",
  "about": "A whip that hits enemies and swings Link over gaps",
  "version": "1.0.0",
  "author": "guffelman"
}
```

Plugins can bring their own models, items, sounds and tests too.

The features that ship with stagekit are in the same list, under Built in. They have no `plugin.json` to install. Use
"Copy to my project" to change the code of one.
