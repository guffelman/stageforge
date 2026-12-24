import type {ComponentType} from "react";

import AssetBrowser from "./AssetBrowser";
import type {Tab} from "./Dock";
import type {PanelProps} from "./panel";
import ProjectPage from "./ProjectPage";
import ScriptPanel from "./ScriptPanel";
import {SETTINGS} from "./settingsPages";

interface BottomTab extends Tab<string> {
  Panel: ComponentType<PanelProps>;
}

export const ASSETS: BottomTab = {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser};
export const BOTTOM_TABS: BottomTab[] = [
  ASSETS,
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel},
  {key: SETTINGS, title: "Project", icon: "project", Panel: ProjectPage},
];

export const tabOf = (place: string) => BOTTOM_TABS.find(({key}) => key === place.split("/")[0]) ?? ASSETS;
