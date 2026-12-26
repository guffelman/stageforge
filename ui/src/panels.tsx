import type {ComponentType} from "react";

import AssetBrowser from "./AssetBrowser";
import ChangesPanel from "./ChangesPanel";
import Console from "./Console";
import CutscenePanel from "./CutscenePanel";
import {CUTSCENES} from "./cutscenes";
import type {Tab} from "./Dock";
import {EFFECTS_TAB} from "./effects";
import EffectsPanel from "./EffectsPanel";
import Empty from "./Empty";
import GameOptions from "./GameOptions";
import GuidePanel, {GUIDE} from "./GuidePanel";
import ItemsPanel from "./ItemsPanel";
import LinkPanel from "./LinkPanel";
import MenuPanel from "./MenuPanel";
import {MISSIONS} from "./missions";
import MissionsPanel from "./MissionsPanel";
import ModelPanel from "./ModelPanel";
import {ITEMS_TAB} from "./modItems";
import Overview from "./Overview";
import type {PanelProps} from "./panel";
import {PLUGINS_TAB} from "./plugins";
import PeoplePanel, {PEOPLE_TAB} from "./PeoplePanel";
import PluginsPanel from "./PluginsPanel";
import ProblemsPanel, {PROBLEMS} from "./ProblemsPanel";
import Profiler from "./Profiler";
import SceneTree from "./SceneTree";
import ScriptPanel from "./ScriptPanel";
import {SETTINGS} from "./settingsPages";
import SidePanel from "./SidePanel";
import SoundPanel from "./SoundPanel";
import StageView from "./StageView";
import {useLatest} from "./store";
import StoryFlags from "./StoryFlags";
import TalkPanel from "./TalkPanel";
import {TALKS} from "./talks";
import TestsPanel, {TESTS_TAB} from "./TestsPanel";
import VersionsPanel, {VERSIONS_TAB} from "./VersionsPanel";

export interface Panel extends Tab<string> {
  Panel: ComponentType<PanelProps>;
}

function InspectorPanel({send}: PanelProps) {
  const {model} = useLatest("model");
  if (model === null) return <SidePanel send={send} />;
  return <ModelPanel key={`${model.archive}/${model.file}`} model={model} send={send} />;
}

function PlayerPanel({height, send}: PanelProps) {
  const {status} = useLatest("player");
  if (status === null) return <Empty icon="person" text="Press Play to see Link here" height={height} />;
  return <LinkPanel status={status} send={send} />;
}

const LIST: Panel[] = [
  {key: "overview", title: "Overview", icon: "project", Panel: Overview},
  {key: PLUGINS_TAB, title: "Plugins", icon: "add", Panel: PluginsPanel},
  {key: SETTINGS, title: "Settings", icon: "settings", Panel: GameOptions},
  {key: GUIDE, title: "Guide", icon: "ask", Panel: GuidePanel},
  {key: VERSIONS_TAB, title: "Versions", icon: "save", Panel: VersionsPanel},
  {key: "view", title: "3D View", icon: "stage", Panel: StageView},
  {key: "scene", title: "Scene", icon: "scene", Panel: SceneTree},
  {key: "changes", title: "Changes", icon: "check", Panel: ChangesPanel},
  {key: "inspector", title: "Inspector", icon: "inspector", Panel: InspectorPanel},
  {key: "link", title: "Link", icon: "person", Panel: PlayerPanel},
  {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser},
  {key: PEOPLE_TAB, title: "People", icon: "person", Panel: PeoplePanel},
  {key: TALKS, title: "Dialog", icon: "talk", Panel: TalkPanel},
  {key: CUTSCENES, title: "Cutscenes", icon: "scene", Panel: CutscenePanel},
  {key: MISSIONS, title: "Missions", icon: "check", Panel: MissionsPanel},
  {key: "story", title: "Story", icon: "story", Panel: StoryFlags},
  {key: ITEMS_TAB, title: "Items", icon: "item", Panel: ItemsPanel},
  {key: EFFECTS_TAB, title: "Effects", icon: "weather", Panel: EffectsPanel},
  {key: "sound", title: "Sound", icon: "sound", Panel: SoundPanel},
  {key: "menu", title: "Menu", icon: "switch", Panel: MenuPanel},
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel},
  {key: TESTS_TAB, title: "Tests", icon: "check", Panel: TestsPanel},
  {key: "profiler", title: "Profiler", icon: "time", Panel: Profiler},
  {key: PROBLEMS, title: "Problems", icon: "warning", Panel: ProblemsPanel},
  {key: "console", title: "Console", icon: "console", Panel: Console},
];

export const PANELS = new Map(LIST.map((panel) => [panel.key, panel]));
