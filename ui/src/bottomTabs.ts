import type {ComponentType} from "react";

import AssetBrowser from "./AssetBrowser";
import Console from "./Console";
import CutscenePanel from "./CutscenePanel";
import {CUTSCENES} from "./cutscenes";
import type {Tab} from "./Dock";
import {EFFECTS_TAB} from "./effects";
import EffectsPanel from "./EffectsPanel";
import GameOptions from "./GameOptions";
import GuidePanel, {GUIDE} from "./GuidePanel";
import ItemsPanel from "./ItemsPanel";
import MenuPanel from "./MenuPanel";
import {MISSIONS} from "./missions";
import MissionsPanel from "./MissionsPanel";
import {ITEMS_TAB} from "./modItems";
import type {PanelProps} from "./panel";
import {PLUGINS_TAB} from "./plugins";
import PluginsPanel from "./PluginsPanel";
import ProblemsPanel, {PROBLEMS} from "./ProblemsPanel";
import Profiler from "./Profiler";
import ScriptPanel from "./ScriptPanel";
import {SETTINGS} from "./settingsPages";
import SoundPanel from "./SoundPanel";
import StoryFlags from "./StoryFlags";
import TalkPanel from "./TalkPanel";
import {TALKS} from "./talks";
import TestsPanel, {TESTS_TAB} from "./TestsPanel";

interface BottomTab extends Tab<string> {
  Panel: ComponentType<PanelProps>;
}

export const ASSETS: BottomTab = {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser};
export const BOTTOM_TABS: BottomTab[] = [
  ASSETS,
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel},
  {key: "sound", title: "Sound", icon: "sound", Panel: SoundPanel},
  {key: TALKS, title: "Dialog", icon: "talk", Panel: TalkPanel},
  {key: CUTSCENES, title: "Cutscenes", icon: "scene", Panel: CutscenePanel},
  {key: MISSIONS, title: "Missions", icon: "check", Panel: MissionsPanel},
  {key: ITEMS_TAB, title: "Items", icon: "item", Panel: ItemsPanel},
  {key: EFFECTS_TAB, title: "Effects", icon: "weather", Panel: EffectsPanel},
  {key: "menu", title: "Menu", icon: "switch", Panel: MenuPanel},
  {key: PLUGINS_TAB, title: "Plugins", icon: "add", Panel: PluginsPanel},
  {key: "story", title: "Story", icon: "story", Panel: StoryFlags},
  {key: SETTINGS, title: "Settings", icon: "settings", Panel: GameOptions},
  {key: TESTS_TAB, title: "Tests", icon: "check", Panel: TestsPanel},
  {key: PROBLEMS, title: "Problems", icon: "warning", Panel: ProblemsPanel},
  {key: "console", title: "Console", icon: "console", Panel: Console},
  {key: "profiler", title: "Profiler", icon: "time", Panel: Profiler},
  {key: GUIDE, title: "Guide", icon: "ask", Panel: GuidePanel},
];

export const tabOf = (place: string) => BOTTOM_TABS.find(({key}) => key === place.split("/")[0]) ?? ASSETS;
