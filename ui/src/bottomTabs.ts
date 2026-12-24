import type {ComponentType} from "react";

import AssetBrowser from "./AssetBrowser";
import Console from "./Console";
import type {Tab} from "./Dock";
import GameOptions from "./GameOptions";
import type {PanelProps} from "./panel";
import ScriptPanel from "./ScriptPanel";
import {SETTINGS} from "./settingsPages";
import SoundPanel from "./SoundPanel";
import StoryFlags from "./StoryFlags";

interface BottomTab extends Tab<string> {
  Panel: ComponentType<PanelProps>;
}

export const ASSETS: BottomTab = {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser};
export const BOTTOM_TABS: BottomTab[] = [
  ASSETS,
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel},
  {key: "sound", title: "Sound", icon: "sound", Panel: SoundPanel},
  {key: "story", title: "Story", icon: "story", Panel: StoryFlags},
  {key: SETTINGS, title: "Settings", icon: "settings", Panel: GameOptions},
  {key: "console", title: "Console", icon: "console", Panel: Console},
];

export const tabOf = (place: string) => BOTTOM_TABS.find(({key}) => key === place.split("/")[0]) ?? ASSETS;
