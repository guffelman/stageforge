import {useMemo} from "react";

import AssetBrowser from "../assets/AssetBrowser";
import ModelPanel from "../assets/ModelPanel";
import PaintPanel from "../assets/PaintPanel";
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
import BuildingsPanel, {BUILDINGS_TAB} from "../stage/BuildingsPanel";
import PropsPanel, {PROPS_TAB} from "../stage/PropsPanel";
import SceneTree from "../stage/SceneTree";
import StageView from "../stage/StageView";
import {useLatest} from "../state/store";
import type {GamePart, WorldPart} from "../state/protocol";
import LayersPanel from "../world/LayersPanel";
import MapPanel from "../world/MapPanel";
import MarkersPanel from "../world/MarkersPanel";
import WorldAssets from "../world/WorldAssets";
import GuidePanel, {GUIDE} from "./GuidePanel";
import SidePanel from "./SidePanel";

function InspectorPanel({send}: PanelProps) {
  const {model} = useLatest("model");
  const {mode} = useLatest("state");
  if (model === null) return <SidePanel send={send} />;
  if (mode === "paint") return <PaintPanel model={model} send={send} />;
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
  {key: "map", title: "Map", icon: "map", Panel: MapPanel, needs: ["regions"]},
  {key: "layers", title: "Layers", icon: "layers", Panel: LayersPanel, needs: ["layers"]},
  {key: "markers", title: "Markers", icon: "flag", Panel: MarkersPanel, needs: ["markers"]},
  {key: "catalogue", title: "World assets", icon: "box", Panel: WorldAssets, needs: ["catalogue"]},
  {key: "assets", title: "Assets", icon: "assets", Panel: AssetBrowser, needs: ["mods"]},
  {key: BUILDINGS_TAB, title: "Buildings", icon: "stage", Panel: BuildingsPanel, needs: ["worlds", "lists"]},
  {key: PROPS_TAB, title: "Props", icon: "assets", Panel: PropsPanel, needs: ["worlds", "lists"]},
  ...STORY_PANELS,
  {key: "sound", title: "Sound", icon: "sound", Panel: SoundPanel, needs: ["mods"]},
  MENU_PANEL,
  {key: "script", title: "Script", icon: "script", Panel: ScriptPanel, needs: ["scripting"]},
  {key: TESTS_TAB, title: "Tests", icon: "check", Panel: TestsPanel, needs: ["scripting", "launcher"]},
  {key: "profiler", title: "Profiler", icon: "time", Panel: Profiler, needs: ["scripting", "launcher"]},
  {key: PROBLEMS, title: "Problems", icon: "warning", Panel: ProblemsPanel},
  {key: "console", title: "Console", icon: "console", Panel: Console, needs: ["log"]},
];

function useParts(): ReadonlySet<GamePart | WorldPart> {
  const {parts} = useLatest("play");
  const {open, layers, models} = useLatest("world");
  const {reading, problem, total} = useLatest("markers");
  const hasMarkers = reading || problem !== "" || total > 0;
  return useMemo(() => {
    const all = new Set<GamePart | WorldPart>(parts);
    all.add(open ? "regions" : "lists");
    if (layers > 0) all.add("layers");
    if (models > 0) all.add("catalogue");
    if (hasMarkers) all.add("markers");
    return all;
  }, [parts, open, layers, models, hasMarkers]);
}

export function usePanels(): Map<string, Panel> {
  const {framework} = useLatest("play");
  const parts = useParts();
  return useMemo(() => {
    const fits = ({needs = [], game = framework}: Panel) => game === framework && needs.every((part) => parts.has(part));
    return new Map(LIST.filter((panel) => framework === "" || fits(panel)).map((panel) => [panel.key, panel]));
  }, [framework, parts]);
}
