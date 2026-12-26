import AssetBrowser from "../assets/AssetBrowser";
import ModelPanel from "../assets/ModelPanel";
import SoundPanel from "../assets/SoundPanel";
import type {Panel, PanelProps} from "../controls/panel";
import {MENU_PANEL, PLAYER_PANEL, STORY_PANELS} from "../courage/panels";
import Console from "../play/Console";
import Profiler from "../play/Profiler";
import TestsPanel, {TESTS_TAB} from "../play/TestsPanel";
import ChangesPanel from "../project/ChangesPanel";
import GameOptions from "../project/GameOptions";
import Overview from "../project/Overview";
import {PLUGINS_TAB} from "../project/plugins";
import PluginsPanel from "../project/PluginsPanel";
import ProblemsPanel, {PROBLEMS} from "../project/ProblemsPanel";
import {SETTINGS} from "../project/settingsPages";
import VersionsPanel, {VERSIONS_TAB} from "../project/VersionsPanel";
import ScriptPanel from "../script/ScriptPanel";
import SceneTree from "../stage/SceneTree";
import StageView from "../stage/StageView";
import {useLatest} from "../state/store";
import GuidePanel, {GUIDE} from "./GuidePanel";
import SidePanel from "./SidePanel";

function InspectorPanel({send}: PanelProps) {
  const {model} = useLatest("model");
  if (model === null) return <SidePanel send={send} />;
  return <ModelPanel key={`${model.archive}/${model.file}`} model={model} send={send} />;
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
  PLAYER_PANEL,
  {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser},
  ...STORY_PANELS,
  {key: "sound", title: "Sound", icon: "sound", Panel: SoundPanel},
  MENU_PANEL,
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel},
  {key: TESTS_TAB, title: "Tests", icon: "check", Panel: TestsPanel},
  {key: "profiler", title: "Profiler", icon: "time", Panel: Profiler},
  {key: PROBLEMS, title: "Problems", icon: "warning", Panel: ProblemsPanel},
  {key: "console", title: "Console", icon: "console", Panel: Console},
];

export const PANELS = new Map(LIST.map((panel) => [panel.key, panel]));
